# Initial full benchmark: 2026-12-04

Actual measurements of `GET /api/users/1`, with an indexed PostgreSQL lookup on every request. This is the initial full run, not the later short check of the report exporter.

- Two wrk threads; 16, 64 and 256 connections; three repetitions per target/scenario.
- Each repetition: 10 seconds warmup and 30 seconds measurement; targets run sequentially with alternating order.
- Both applications: four workers, 2 CPU quota, 512 MiB; shared Nginx: 1 CPU, 128 MiB; PostgreSQL: 1 CPU, 512 MiB; generator: 2 CPU, 512 MiB.
- C uses its minimal read-only ORM. PHP uses Laravel 13.0.0, PHP 8.4.16, Eloquent and PHP-FPM, with OPcache and route/config caches enabled.
- PostgreSQL 17.7 and Nginx 1.28.0; 10,000 seeded users; no application response cache.

| Target | Connections | Mean req/s | Median req/s | Median run p50 (ms) | Median run p99 (ms) |
|---|---:|---:|---:|---:|---:|
| laravel-c | 16 | 4,165.59 | 3,960.24 | 3.020 | 54.330 |
| laravel-php | 16 | 307.98 | 326.27 | 49.780 | 114.120 |
| laravel-c | 64 | 5,306.99 | 5,973.24 | 7.450 | 66.960 |
| laravel-php | 64 | 354.84 | 345.15 | 188.100 | 360.590 |
| laravel-c | 256 | 5,575.94 | 5,568.12 | 46.130 | 191.600 |
| laravel-php | 256 | 249.46 | 254.09 | 956.950 | 1690.000 |

All **18 measured runs and their warmups passed validation**. Total measured requests: **1,439,176**. No socket, HTTP or payload errors were recorded.

**p95 was not captured by this initial exporter.** No p95 is inferred from p90/p99. The current `make bench` runner records mean, median and p95 latency per run, and writes the more detailed Markdown report automatically.

Each summary percentile above is the median of three run percentiles, not a pooled percentile. Throughput varied between repetitions; consult [samples.json](samples.json) and [raw wrk output](raw/) before drawing conclusions. One resource observation during C traffic reached the PostgreSQL 1 CPU quota. This local run compares these stacks, not full framework feature parity.

The endpoint application source at this revision totals 36 physical / 32 non-empty lines for C, including headers, and 54 physical / 45 non-empty lines for PHP. Scope: route, controller and model files; comments count; shared framework, router, ORM implementation, tests and infrastructure are excluded. The current exporter lists each file and its hash.

To reproduce the procedure, see [benchmark methodology](../../docs/BENCHMARKS.md). These historical results are not a promise of identical numbers on another machine.
