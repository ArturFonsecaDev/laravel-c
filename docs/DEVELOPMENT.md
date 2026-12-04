# Development and verification

Run commands from the repository root.

## Verification

`make smoke` checks both APIs, ID boundaries, status codes, JSON escaping, repeated keep-alive requests, and live reads after updating the fixture. It restores the fixture, stops PostgreSQL to check `503` responses, then restarts it and verifies recovery. Run it while no benchmark or other consumer is using this disposable environment.

`make memory` builds a separate C image with AddressSanitizer, UndefinedBehaviorSanitizer and leak detection, runs the integration checks, then stops the server cleanly and checks its logs. Sanitizers are never enabled in measured images. Diagnostics are saved to `results/memory.log`.

Optional host-only checks, requiring a C compiler and Python 3:

```sh
make test
make test-sanitize
python3 -m unittest discover -s tests -p '*_test.py' -v
```

Native builds additionally need development packages for libevent, libpq and json-c, plus pkg-config. Production C flags are `-O3 -DNDEBUG -std=c11 -Wall -Wextra -Wpedantic`. `PORT` and `WORKERS` configure the server; standard `PG*` environment variables configure its database connection.

`make down` preserves the database volume. To rebuild the seed from scratch:

```sh
docker compose down -v
make up
```


[Back to the pitch deck](../README.md).
