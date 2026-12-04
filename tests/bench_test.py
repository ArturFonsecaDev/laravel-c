"""Tests for rejecting misleading benchmark results, runnable without Docker."""
import importlib.util
from pathlib import Path
import unittest
from unittest import mock
import contextlib
import io
import json
import os
import tempfile
from types import SimpleNamespace

spec = importlib.util.spec_from_file_location("bench", Path(__file__).parents[1] / "scripts/bench.py")
bench = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bench)

OUTPUT = """Running 30s test @ http://gateway:8080/api/users/1
  2 threads and 16 connections
  Latency Distribution
     50%  900.00us
     75%    1.20ms
     90%    2.00ms
     99%    0.01s
  30000 requests in 30.00s, 5.00MB read
Requests/sec:   1000.00
Transfer/sec:    170.00KB
Validation errors: 0
Mean latency (ms): 1.250000
Median latency (ms): 0.900000
P95 latency (ms): 4.200000
"""


class BenchParsingTests(unittest.TestCase):
    def test_valid_run_and_latency_units(self):
        result = bench.parse_wrk(OUTPUT, 0)
        self.assertTrue(result["valid"])
        self.assertEqual(result["requests_per_second"], 1000)
        self.assertEqual(result["latency_ms"]["50"], .9)
        self.assertEqual(result["latency_ms"]["99"], 10)
        self.assertEqual(result["latency_ms"]["95"], 4.2)
        self.assertEqual(result["mean_latency_ms"], 1.25)

    def test_reject_errors_and_missing_measurements(self):
        cases = [
            (OUTPUT + "Socket errors: connect 0, read 0, write 0, timeout 1\n", 0),
            (OUTPUT + "Non-2xx or 3xx responses: 10\n", 0),
            (OUTPUT.replace("Validation errors: 0", "Validation errors: 1"), 0),
            (OUTPUT.replace("Validation errors: 0", ""), 0),
            (OUTPUT.replace("30000 requests", "0 requests"), 0),
            (OUTPUT.replace("P95 latency (ms): 4.200000", ""), 0),
            (OUTPUT.replace("Mean latency (ms): 1.250000", ""), 0),
            (OUTPUT.replace("Median latency (ms): 0.900000", ""), 0),
            (OUTPUT, 1), ("", 0),
        ]
        for output, status in cases:
            with self.subTest(output=output, status=status):
                self.assertFalse(bench.parse_wrk(output, status)["valid"])


class BenchmarkReportTests(unittest.TestCase):
    def exercise(self, invalid_warmup=False):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            calls = []

            def execute(url, concurrency, duration):
                calls.append((url, concurrency, duration))
                code = 1 if invalid_warmup and len(calls) == 1 else 0
                return ["wrk", url], OUTPUT, bench.parse_wrk(OUTPUT, code)

            with mock.patch.dict(os.environ, {"BENCH_DURATION": "2", "BENCH_WARMUP": "1",
                                              "BENCH_REPETITIONS": "2"}), \
                 mock.patch.object(bench, "execute", side_effect=execute), \
                 mock.patch.object(bench, "preflight"), \
                 mock.patch.object(bench.time, "sleep"), \
                 mock.patch.object(bench.subprocess, "run", return_value=SimpleNamespace(stdout="test", stderr="")), \
                 contextlib.redirect_stdout(io.StringIO()):
                exitcode = bench.main(root)
            result = next(root.iterdir())
            report = (result / "report.md").read_text()
            samples = json.loads((result / "samples.json").read_text())
            return exitcode, report, samples, calls

    def test_repetition_order_and_complete_report(self):
        exitcode, report, samples, calls = self.exercise()
        self.assertEqual(exitcode, 0)
        self.assertEqual(len(samples), 12)
        self.assertEqual(len(calls), 24)
        self.assertEqual([s["target"] for s in samples[:4]],
                         ["laravel-c", "laravel-php", "laravel-php", "laravel-c"])
        self.assertNotIn("INVALID", report)
        self.assertIn("Short validation run", report)
        self.assertIn("Mean req/s | Median req/s", report)
        self.assertIn("4.200", report)
        self.assertIn("Endpoint application lines", report)
        self.assertIn("app/Models/User.h", report)
        self.assertTrue(all(s["valid"] for s in samples))

    def test_failed_warmup_invalidates_entire_scenario(self):
        exitcode, report, samples, calls = self.exercise(invalid_warmup=True)
        self.assertEqual(exitcode, 1)
        self.assertFalse(samples[0]["valid"])
        self.assertIn("| laravel-c | 16 | 1/2 | INVALID | INVALID | INVALID |", report)


class DetailedReportTests(unittest.TestCase):
    def test_means_and_medians_are_distinct_and_p95_is_not_interpolated(self):
        samples = []
        for index, (rps, mean, p50, p95, p99) in enumerate([
            (100, 1, 1, 2, 3), (200, 3, 2, 4, 5), (900, 8, 5, 9, 10),
        ], 1):
            sample = bench.parse_wrk(OUTPUT, 0)
            sample.update(target="laravel-c", concurrency=16, repetition=index,
                          requests_per_second=rps, mean_latency_ms=mean)
            sample["latency_ms"].update({"50": p50, "95": p95, "99": p99})
            samples.append(sample)
        metadata = {"repetitions": 3, "duration_seconds": 30, "warmup_seconds": 10,
                    "threads": 2, "targets": {"laravel-c": "test"}, "concurrency": [16]}
        report = bench.render_report(samples, metadata, {})
        self.assertIn("| laravel-c | 16 | 3/3 | 400.00 | 200.00 | 4.000 | 2.000 | 4.000 | 5.000 |", report)
        self.assertNotIn("Short validation run", report)
        self.assertIn("not percentiles of pooled requests", report)

    def test_line_count_scope_and_blank_line_definition(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for files in bench.ENDPOINT_FILES.values():
                for role, relative in files:
                    path = root / relative
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_text("// comment counts\n\ncode();\n")
            counts = bench.endpoint_lines(root)
            for target, files in bench.ENDPOINT_FILES.items():
                self.assertEqual(counts[target]["physical_lines"], len(files) * 3)
                self.assertEqual(counts[target]["nonempty_lines"], len(files) * 2)
                self.assertTrue(all(len(row["sha256"]) == 64 for row in counts[target]["files"]))
            (root / "app/Models/User.h").unlink()
            with self.assertRaises(FileNotFoundError):
                bench.endpoint_lines(root)


if __name__ == "__main__":
    unittest.main()
