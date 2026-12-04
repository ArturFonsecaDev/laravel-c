"""Sequential, validated wrk runs; no third-party Python dependencies."""
import datetime
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import statistics
import subprocess
import sys
import time
from urllib.request import urlopen

EXPECTED = {"id": 1, "name": "Taylor", "email": "taylor@example.com"}
TARGETS = {
    "laravel-c": os.environ.get("C_URL", "http://gateway:8080") + "/api/users/1",
    "laravel-php": os.environ.get("PHP_URL", "http://gateway:8081") + "/api/users/1",
}


ENDPOINT_FILES = {
    "laravel-c": [
        ("route", "routes/api.c"),
        ("controller", "app/Http/Controllers/UserController.c"),
        ("controller header", "app/Http/Controllers/UserController.h"),
        ("model", "app/Models/User.c"),
        ("model header", "app/Models/User.h"),
    ],
    "laravel-php": [
        ("route", "baseline/laravel/routes/api.php"),
        ("controller", "baseline/laravel/app/Http/Controllers/UserController.php"),
        ("model", "baseline/laravel/app/Models/User.php"),
    ],
}


def endpoint_lines(source_root):
    counts = {}
    for target, files in ENDPOINT_FILES.items():
        rows = []
        for role, relative in files:
            data = (source_root / relative).read_bytes()
            lines = data.decode("utf-8").splitlines()
            rows.append({"role": role, "path": relative, "physical_lines": len(lines),
                         "nonempty_lines": sum(bool(line.strip()) for line in lines),
                         "sha256": hashlib.sha256(data).hexdigest()})
        counts[target] = {
            "endpoint": "/api/users/1", "files": rows,
            "physical_lines": sum(row["physical_lines"] for row in rows),
            "nonempty_lines": sum(row["nonempty_lines"] for row in rows),
        }
    return counts


def latency_ms(value):
    match = re.fullmatch(r"([0-9.]+)(us|ms|s|m)", value)
    if not match:
        raise ValueError(f"Unrecognized wrk latency: {value}")
    return float(match[1]) * {"us": .001, "ms": 1, "s": 1000, "m": 60000}[match[2]]


def parse_wrk(output, returncode):
    rps = re.search(r"Requests/sec:\s+([0-9.]+)", output)
    requests = re.search(r"(\d+) requests in", output)
    validations = re.search(r"Validation errors:\s+(\d+)", output)
    sockets = re.search(r"Socket errors: connect (\d+), read (\d+), write (\d+), timeout (\d+)", output)
    status_errors = re.search(r"Non-2xx or 3xx responses:\s+(\d+)", output)
    percentiles = {key: latency_ms(value) for key, value in
                   re.findall(r"^\s+(50|75|90|99)%\s+(\S+)", output, re.MULTILINE)}
    extra = {name: re.search(label + r":\s+([0-9.]+)", output) for name, label in [
        ("mean", r"Mean latency \(ms\)"),
        ("median", r"Median latency \(ms\)"),
        ("p95", r"P95 latency \(ms\)"),
    ]}
    if extra["median"]:
        percentiles["50"] = float(extra["median"][1])
    if extra["p95"]:
        percentiles["95"] = float(extra["p95"][1])
    errors = {
        "socket": sum(map(int, sockets.groups())) if sockets else 0,
        "http": int(status_errors[1]) if status_errors else 0,
        "validation": int(validations[1]) if validations else None,
    }
    valid = (returncode == 0 and rps is not None and requests is not None
             and int(requests[1]) > 0 and validations is not None
             and not any(errors.values()) and all(extra.values()) and len(percentiles) == 5)
    return {
        "valid": valid, "returncode": returncode,
        "requests_per_second": float(rps[1]) if rps else None,
        "requests": int(requests[1]) if requests else 0,
        "mean_latency_ms": float(extra["mean"][1]) if extra["mean"] else None,
        "latency_ms": percentiles, "errors": errors,
    }


def positive_env(name, default):
    value = int(os.environ.get(name, default))
    if value <= 0:
        raise ValueError(f"{name} must be positive")
    return value


def preflight(url):
    with urlopen(url, timeout=12) as response:
        if response.status != 200 or json.load(response) != EXPECTED:
            raise RuntimeError(f"Unexpected benchmark response: {url}")


def read_optional(path):
    try:
        return Path(path).read_text().strip()
    except OSError:
        return None


def execute(url, concurrency, duration):
    command = ["wrk", "-t2", f"-c{concurrency}", f"-d{duration}s", "--timeout", "5s",
               "--latency", "-s", "/work/scripts/verify.lua", url]
    try:
        run = subprocess.run(command, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             timeout=duration + 30, check=False)
        output, returncode = run.stdout, run.returncode
    except subprocess.TimeoutExpired as error:
        output = error.stdout or ""
        if isinstance(output, bytes):
            output = output.decode(errors="replace")
        output += "\nBenchmark process exceeded its deadline.\n"
        returncode = 124
    return command, output, parse_wrk(output, returncode)


def render_report(samples, metadata, counts):
    repetitions = metadata["repetitions"]
    short = metadata["duration_seconds"] < 30 or repetitions < 3 or metadata["warmup_seconds"] < 10
    lines = ["# Laravel C vs Laravel PHP", "",
             "Endpoint: `GET /api/users/1`, with a real PostgreSQL lookup and model hydration.", "",
             f"Warmup: {metadata['warmup_seconds']}s; measurement: {metadata['duration_seconds']}s; "
             f"repetitions: {repetitions}; wrk threads: {metadata['threads']}.", ""]
    if short:
        lines += ["**Short validation run. These timings are not the default benchmark.**", ""]
    lines += ["## Scenario summary", "",
              "| Target | Connections | Valid runs | Mean req/s | Median req/s | Mean latency (ms) | Median latency p50 (ms) | Latency p95 (ms) | Latency p99 (ms) |",
              "|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for concurrency in metadata["concurrency"]:
        for name in metadata["targets"]:
            selected = [s for s in samples if s["target"] == name and s["concurrency"] == concurrency]
            good = [s for s in selected if s["valid"]]
            if len(good) == repetitions and len(selected) == repetitions:
                values = [
                    f"{statistics.mean(s['requests_per_second'] for s in good):,.2f}",
                    f"{statistics.median(s['requests_per_second'] for s in good):,.2f}",
                    f"{statistics.mean(s['mean_latency_ms'] for s in good):.3f}",
                    *[f"{statistics.median(s['latency_ms'][p] for s in good):.3f}" for p in ["50", "95", "99"]],
                ]
            else:
                values = ["INVALID"] * 6
            lines.append(f"| {name} | {concurrency} | {len(good)}/{repetitions} | " + " | ".join(values) + " |")
    lines += ["", "Mean req/s and mean latency are arithmetic means of the per-run values. "
              "Summary p50, p95 and p99 are medians of the per-run percentiles, not percentiles of pooled requests. "
              "A per-run p95 means 95% of the latency histogram observations are at or below that value. "
              "Groups with any invalid or missing run have no aggregate statistics.", "",
              "## Individual measurements", "",
              "| Target | Connections | Run | Valid | Requests | Req/s | Mean latency (ms) | Median p50 (ms) | p95 (ms) | p99 (ms) | Socket errors | HTTP errors | Payload errors |",
              "|---|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for sample in samples:
        def number(value):
            return f"{value:.3f}" if value is not None else "unavailable"
        errors = sample["errors"]
        values = [sample["mean_latency_ms"], *[sample["latency_ms"].get(p) for p in ["50", "95", "99"]]]
        lines.append(f"| {sample['target']} | {sample['concurrency']} | {sample['repetition']} | "
                     f"{'yes' if sample['valid'] else 'NO'} | {sample['requests']} | "
                     f"{number(sample['requests_per_second'])} | " + " | ".join(map(number, values)) +
                     f" | {errors['socket']} | {errors['http']} | {errors['validation']} |")
    lines += ["", "## Endpoint application lines", "",
              "Counts cover the route, controller and model files for `/api/users/1`, including C headers. "
              "Physical lines include blank lines; non-empty lines exclude only blank lines, so comments, "
              "imports, braces and declarations count. Shared router/ORM/HTTP code, framework/vendor code, "
              "tests, seed SQL and Docker configuration are excluded on both sides. "
              "These are whole-file application counts, not the number of lines executed per request.", "",
              "| Target | Endpoint | Physical lines | Non-empty lines |",
              "|---|---|---:|---:|"]
    for target, count in counts.items():
        lines.append(f"| {target} | `{count['endpoint']}` | {count['physical_lines']} | {count['nonempty_lines']} |")
    lines += ["", "| Target | Role | File | Physical lines | Non-empty lines |",
              "|---|---|---|---:|---:|"]
    for target, count in counts.items():
        for row in count["files"]:
            lines.append(f"| {target} | {row['role']} | `{row['path']}` | {row['physical_lines']} | {row['nonempty_lines']} |")
    lines += ["", "Source counts and SHA-256 hashes are captured before load generation in `line-counts.json`. "
              "Rebuild the applications with `make up` after changing endpoint source so the images match that source.", "",
              "## Methodology and limits", "",
              "Targets run sequentially, alternating order between repetitions. Both have Nginx ingress "
              "and four application workers. Every response is checked for status and fixture payload; "
              "failed warmups also invalidate measurements. Commands, errors and p75/p90 are in `samples.json`; "
              "raw wrk output and environment snapshots are saved alongside this report.", "",
              "wrk uses closed-loop load; its histogram correction affects latency statistics. "
              "Response validation adds client overhead. The database, gateway or load generator can limit "
              "throughput. These results compare this minimal C application with this Laravel PHP-FPM "
              "configuration, not general framework performance."]
    return "\n".join(lines) + "\n"


def main(result_root=Path("/results")):
    duration = positive_env("BENCH_DURATION", 30)
    warmup = positive_env("BENCH_WARMUP", 10)
    repetitions = positive_env("BENCH_REPETITIONS", 3)
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    result_dir = result_root / stamp
    result_dir.mkdir(parents=True)
    source_root = Path(os.environ.get("SOURCE_ROOT", Path(__file__).resolve().parents[1]))
    counts = endpoint_lines(source_root)
    (result_dir / "line-counts.json").write_text(json.dumps(counts, indent=2) + "\n")
    version = subprocess.run(["wrk", "--version"], capture_output=True, text=True, check=False)
    metadata = {
        "report_schema": 2, "timestamp": stamp, "platform": platform.platform(), "cpu_count_visible": os.cpu_count(),
        "cpu_info": read_optional("/proc/cpuinfo"),
        "cpu_quota": read_optional("/sys/fs/cgroup/cpu.max"),
        "cpuset": read_optional("/sys/fs/cgroup/cpuset.cpus.effective"),
        "memory_limit": read_optional("/sys/fs/cgroup/memory.max"),
        "wrk_version": version.stdout + version.stderr,
        "targets": TARGETS, "duration_seconds": duration, "warmup_seconds": warmup,
        "repetitions": repetitions, "threads": 2, "concurrency": [16, 64, 256],
        "validation": "Lua checks status and exact fixture JSON on every response",
    }
    (result_dir / "metadata.json").write_text(json.dumps(metadata, indent=2) + "\n")
    # Copy the dependency/image snapshot made immediately before this run.
    snapshot = result_root / "environment"
    if snapshot.exists():
        import shutil
        shutil.copytree(snapshot, result_dir / "environment")
    samples = []
    for concurrency in [16, 64, 256]:
        for repetition in range(1, repetitions + 1):
            order = list(TARGETS) if repetition % 2 else list(reversed(TARGETS))
            for name in order:
                url = TARGETS[name]
                preflight(url)
                stem = f"{name}-c{concurrency}-r{repetition}"
                print(f"Warmup: {stem} ({warmup}s)", flush=True)
                _, warm_output, warm = execute(url, concurrency, warmup)
                (result_dir / f"{stem}-warmup.txt").write_text(warm_output)
                print(f"Measure: {stem} ({duration}s)", flush=True)
                command, output, measured = execute(url, concurrency, duration)
                (result_dir / f"{stem}.txt").write_text(output)
                measured.update(target=name, concurrency=concurrency, repetition=repetition,
                                command=command, warmup_valid=warm["valid"])
                measured["valid"] = measured["valid"] and warm["valid"]
                try:
                    preflight(url)
                except Exception as error:
                    measured["valid"] = False
                    measured["postflight_error"] = str(error)
                samples.append(measured)
                (result_dir / "samples.json").write_text(json.dumps(samples, indent=2) + "\n")
                print(f"  valid={measured['valid']}, req/s={measured['requests_per_second']}", flush=True)
                time.sleep(1)
    report = render_report(samples, metadata, counts)
    (result_dir / "report.md").write_text(report)
    print(report, flush=True)
    print(f"Results: {result_dir}")
    return 0 if all(s["valid"] for s in samples) else 1


if __name__ == "__main__":
    sys.exit(main())
