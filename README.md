# Laravel C

**English** · [Português brasileiro](README.pt-BR.md)

### The PHP Framework. Without PHP. Or adult supervision.

**Expressive routes. Fluent models. Undefined behavior with a product roadmap.**

Laravel C brings the developer experience you love to a language where a variable can outlive its right to exist. We kept the controllers, the models and the Artisan branding. We replaced the garbage collector with personal accountability.

The C stands for **Concern**.

> **Independent parody. Real executable. One actual endpoint.**
> This project is not affiliated with or endorsed by Laravel or its maintainers. The jokes are ambitious. The implementation is deliberately small.

## How we got here

This project was inspired by **[pihedy/laravel-cobol](https://github.com/pihedy/laravel-cobol)**, which gave us the idea of bringing the Laravel experience to a language that had other plans.

After seeing Laravel in COBOL, we asked the only question a responsible engineering team could ask:

**What if the framework could also crash the framework?**

Credit to that project for the inspiration. This repository contains an independent C implementation and an entirely separate incident waiting to happen.

## The future is manually allocated

You already trust C with your operating system, your database and your compiler. Surely it can be trusted with fetching one user.

Laravel C is a full-stack vision with a one-endpoint budget. Our architecture reaches all the way down the stack. Occasionally, past the end of it.

| Business requirement | Our solution |
|---|---|
| Developer happiness | `Route.get(...)` |
| Elegant data access | `User.find(1)` |
| Horizontal scaling | Four processes agreeing to ignore each other |
| Memory management | Direct ownership. Direct consequences. |
| Serverless | Aspirational. A sufficiently bad pointer removes the server. |
| Cloud native | Everything is in Docker, so the pointers have housing. |
| AI ready | An agent wrote C. A human authorized the Docker daemon. |
| Zero-cost abstractions | The invoice arrives during debugging. |
| Enterprise support | Open an issue. We will look concerned. |

## Install the consequences

You need Docker Engine, Compose v2 and a POSIX shell. Make is optional. The containers bring the compilers, PHP, PostgreSQL and the load generator. The first build downloads dependencies; subsequent builds download your remaining optimism.

```sh
make up
make smoke
make bench
```

- **C:** <http://localhost:8080/api/users/1>
- **PHP control group:** <http://localhost:8081/api/users/1>

Both return the same user from PostgreSQL:

```json
{"id":1,"name":"Taylor","email":"taylor@example.com"}
```

No host PHP, Composer or C toolchain required. We containerized the entire argument.

<details>
<summary>I have Docker but refuse to install Make on principle.</summary>

```sh
docker compose up --build -d --wait
docker compose cp laravel:/app/composer.lock baseline/laravel/composer.lock
sh scripts/smoke.sh
sh scripts/bench.sh
docker compose down
```

</details>

`make down` stops the environment and preserves the database volume. Ports are bound to localhost. The credentials and application key in Compose are disposable benchmark fixtures.

## Expressive routing, now with header files

```c
// routes/api.c
return Route.get("/api/users/{id}", UserController.show);
```

That is a real route declaration. The function pointer has a job title now.

## Eloquent, after budget cuts

The entire model definition:

```c
// app/Models/User.c
MODEL(User, "users", "id, name, email");
```

The controller can return it directly:

```c
respond_model(request, User.find(id));
```

Or embrace the fluent experience:

```c
respond_model(request, User.query().where("id", 1).first());
```

C does not support `User::find(1)`, so we used `User.find(1)`. Removing one colon reduced punctuation overhead by 50%. Investor relations has been notified.

`respond_model` consumes the result. When using a result yourself, release it:

```c
ModelResult user = User.find(1);

// Admire your hydrated attributes.
model_release(&user);
```

The ORM supports `find`, one integer `id` predicate and `first`. No writes, relationships or arbitrary filters. Each thread has one immediate fluent chain; complete it before starting another. `find` is independent of that chain. [Actual API contract](docs/API.md).

## Feature completeness is a state of mind

| Feature | Engineering status | Marketing status |
|---|---|---|
| Expressive GET routes | Implemented for one terminal `{id}` parameter | Routing revolution |
| Controllers | Implemented | MVC has been saved |
| Read-only models | Implemented | Eloquent, spiritually |
| PostgreSQL | Real parameterized queries via libpq | Data synergy achieved |
| JSON | Real serialization via json-c | Structured thought leadership |
| Artisan | `serve`, `list`, `--version` | A developer productivity platform |
| Benchmark suite | Real, reproducible, validates every response | A graph with consequences |
| Blade | Not implemented | String strategy under review |
| Queues | Not implemented | Every request already waits for something |
| Authentication | Not implemented | Please do not put this on the internet |
| Garbage collector | Not implemented | No unsolicited memory opinions |
| Second endpoint | Not implemented | Pending Series A |

HTTP parsing is handled by libevent. PostgreSQL connections are created after fork and reused by each worker. Route matching, model hydration and database lookups are real. This is a small application with framework-shaped conveniences, not a replacement for Laravel.

## We benchmarked the joke

We could have typed a large number into a table. Instead, we wrote a load generator wrapper and gave the database a CPU quota. This was less efficient for the README department.

The [initial full run](benchmarks/2026-12-04/report.md) measured `GET /api/users/1` with a real PostgreSQL lookup, Nginx in front of both applications, four workers per application, and Laravel PHP using Eloquent with PHP-FPM and OPcache.

**Median requests per second across three 30-second measurements:**

| Concurrent connections | Laravel C | Laravel PHP |
|---|---:|---:|
| 16 | 3,960.24 | 326.27 |
| 64 | 5,973.24 | 345.15 |
| 256 | 5,568.12 | 254.09 |

All 18 measured runs passed payload, HTTP and socket validation: **1,439,176 actual requests**. No errors were promoted to throughput.

These are results for this tiny C application and this PHP-FPM configuration. They do not establish general framework superiority. The shared PostgreSQL instance had a 1 CPU quota and reached it during one C traffic observation. Repetitions varied. [Raw measurements and limitations](benchmarks/2026-12-04/report.md).

The marketing department has interpreted the results as permission to order hoodies. The engineering department has requested another measurement.

### Run your own argument

```sh
make bench
```

The suite runs both applications sequentially with **16 / 64 / 256 connections**, **10 seconds of warmup**, and **three 30-second measurements** per scenario. Budget approximately 12 minutes. It writes `results/<UTC timestamp>/report.md` with:

- Mean and median requests per second.
- Mean, median, p95 and p99 latency per run, plus clearly defined summary aggregates.
- Invalid runs and error counts.
- Endpoint line counts, including the exact files counted.
- Adjacent raw output, source hashes and environment snapshots.

The initial archived run predates p95 capture. Its missing p95 was not reverse-engineered from vibes. The current runner reads p95 directly from wrk's histogram.

| `/api/users/1` application code | Physical lines | Non-empty lines |
|---|---:|---:|
| Laravel C | 36 | 32 |
| Laravel PHP | 54 | 45 |

Counts include route, controller and model files, including C headers. Comments and declarations count. Shared framework/ORM/server code, tests and infrastructure are excluded on both sides. This is an application-source comparison, not a claim that C implements Laravel in 36 lines.

[Benchmark methodology, aggregation rules and reproducibility](docs/BENCHMARKS.md).

## Quality assurance, against all expectations

```sh
make smoke    # HTTP behavior, JSON escaping, live DB updates, outage and recovery
make memory   # Separate sanitizer image; no sanitizers in benchmark measurements
```

The integration suite and AddressSanitizer, UndefinedBehaviorSanitizer and leak checks passed for the initial full-run revision. We checked the pointers before inviting the investors.

Supported statuses: `200`, `400` for invalid IDs, `404` for missing routes/users, `405` for unsupported route methods and `503` for an unavailable database. Database IDs are positive 32-bit integers. The seed contains 10,000 users because one user was not enterprise enough.

[Development commands and native builds](docs/DEVELOPMENT.md).

## Testimonials from people who do not exist

> “Our stack is finally full. The debugger confirms it.”
> — An imaginary CTO

> “We migrated from PHP to C and immediately became a systems company.”
> — A fictional founder updating their bio

> “I asked for a framework. It gave me a compiler warning and equity.”
> — A hypothetical senior developer

## Roadmap

1. Fetch one user.
2. Benchmark fetching one user.
3. Publish an architectural manifesto about fetching one user.
4. Add a second endpoint after the hiring freeze.
5. Launch Pointer Cloud. Pricing per allocated byte. Freeing is an enterprise feature.
6. Acquire the garbage collector and discontinue it.

Only the first two are engineering deliverables. The rest are a cry for product management.

## Contributing

Pull requests welcome. Keep the implementation small, the measurements reproducible and the README disproportionately confident. New ORM features should arrive with tests and an explanation of who owns the memory.

Please read the diff. The fictional CTO in the previous section is not on call.

## License and credits

Code: [MIT](LICENSE). Dependencies retain their own licenses.

The idea was inspired by [pihedy/laravel-cobol](https://github.com/pihedy/laravel-cobol). Give that project a star if it also made you ask a question that should have remained rhetorical.

Laravel and its ecosystem names belong to their respective owners. This is an independent satirical project, not an official port or an endorsed product.

**Laravel C. Make something wonderful. Then remember where you allocated it.**
