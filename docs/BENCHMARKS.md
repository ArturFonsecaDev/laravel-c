# Benchmark methodology

Run commands from the repository root.

## Benchmark contract

The PHP control group is Laravel **13.0.0**, PHP **8.4.16**, Nginx **1.28.0**, four static PHP-FPM workers, OPcache enabled, debug disabled, and cached configuration/routes. Laravel uses an actual Eloquent `User` model and `User::find($id)`, without authentication, sessions, throttling, or response caching. The configuration follows the [Laravel deployment guidance](https://laravel.com/docs/deployment).

Both targets load the same three user attributes by primary key from the **same PostgreSQL 17.7 instance**, using bound parameters and `LIMIT 1`. Eloquent selects all columns of the three-column table; the C model explicitly declares those columns. Both hydrate model attributes and reuse database connections. PostgreSQL has a two-second statement timeout. Neither caches the response or the selected user in application memory. PostgreSQL's normal page cache remains enabled: this is a warm, indexed lookup workload.

| Resource | Configuration |
|---|---|
| C application | 4 workers, 2 CPU quota, 512 MiB |
| PHP-FPM application | 4 workers, 2 CPU quota, 512 MiB |
| Shared Nginx | 1 worker, 1 CPU quota, 128 MiB |
| Shared PostgreSQL | 1 CPU quota, 512 MiB |
| Load generator | 2 threads, 2 CPU quota, 512 MiB |

Nginx exposes plain HTTP with compression and access logging disabled. Client keep-alive is enabled for both targets. Nginx uses HTTP upstream connections for C and FastCGI for PHP. FastCGI connection retention is disabled so idle upstream sockets cannot monopolize the four FPM workers. This difference and the PHP request lifecycle are part of the measured stacks.

`make bench` runs the targets **sequentially**, alternating their order between repetitions:

- Concurrency: **16, 64, 256** connections.
- Each sample: **10 seconds warmup**, then **30 seconds measurement**.
- **Three measurements** per target and concurrency: about 12 minutes total, plus setup.
- Lua checks every response's status and exact fixture JSON. Socket errors, timeouts, non-success responses, wrong payloads, or failed warmups invalidate that sample.
- Reports show mean/median throughput and mean/p50/p95/p99 latency, with a per-run breakdown. Aggregates are shown only when every sample in the scenario is valid.

A short infrastructure check is available; do not present its results as the default benchmark:

```sh
BENCH_DURATION=3 BENCH_WARMUP=1 BENCH_REPETITIONS=1 make bench
```

Results go to `results/<UTC timestamp>/`:

- `report.md`: mean/median throughput, mean/p50/p95/p99 latency, individual measurements and endpoint line counts.
- `samples.json`: commands, validity, throughput, mean latency, p50/p75/p90/p95/p99 and error counts.
- `line-counts.json`: physical/non-empty lines and SHA-256 hashes for each endpoint source file.
- `*.txt`: raw wrk output, including warmups.
- `metadata.json`: timing settings, load-generator platform, CPU information and cgroup limits.
- `environment/`: Compose settings, Docker host information, image IDs/digests, C library/compiler versions, PHP packages, and the resolved Composer lockfile.

The summary uses the arithmetic mean of the per-run mean latencies and the median of each per-run percentile. Thus its p95 column is the median of run p95 values, not a pooled p95 across all requests. Per-run p95 is captured directly from wrk's latency histogram by the Lua script; it is not interpolated from p90/p99.

The endpoint size comparison counts the complete route, controller and model source files, including C headers. Both physical and non-empty lines are shown, with a file-by-file breakdown. Comments/imports/declarations count; shared framework/ORM/server code, vendor code, tests and infrastructure do not. Rebuild with `make up` after endpoint changes to keep measured images consistent with the source being counted.

A curated full-run sample, including raw wrk output, is archived in [benchmarks/2026-12-04](../benchmarks/2026-12-04/report.md). New local runs remain ignored under `results/`. The archived initial run predates p95 capture; p95 is intentionally unavailable there. The current runner captures p95 directly. Results describe these two applications and this machine. The C version implements a fraction of Laravel's facilities. wrk uses closed-loop load and response validation consumes client CPU; if the generator, Nginx, or PostgreSQL saturates, increasing application performance may not increase measured throughput. Both backends remain running, with only one receiving benchmark traffic at a time; readiness probes add a small background load.

Framework and key service image versions are pinned. Debian base tags and distribution package repositories can change. The initial Composer resolution can also change until its generated lockfile is retained. Preserve the exported lockfile and image snapshots; for byte-for-byte rebuilds, archive built images or pin their recorded digests and package sources.


[Back to the marketing department](../README.md).
