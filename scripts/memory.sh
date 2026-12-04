#!/bin/sh
set -eu
mkdir -p results
docker compose build c-sanitize tools
finish() {
    docker compose stop c-sanitize >/dev/null
    docker compose logs --no-color c-sanitize > results/memory.log 2>&1
}
trap finish EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
docker compose up -d --wait c-sanitize
docker compose run --rm --no-deps -e C_URL=http://c-sanitize:8080 tools tests/smoke.py
finish
trap - EXIT INT TERM
if grep -E 'ERROR: (AddressSanitizer|LeakSanitizer)|runtime error:|AddressSanitizer:DEADLYSIGNAL|LeakSanitizer has encountered a fatal error' results/memory.log; then
    echo 'Memory diagnostics failed; see results/memory.log' >&2
    exit 1
fi
container_id=$(docker compose ps -aq c-sanitize)
exit_code=$(docker inspect --format '{{.State.ExitCode}}' "$container_id")
if [ "$exit_code" != 0 ]; then
    echo "Sanitized server exited with status $exit_code; see results/memory.log" >&2
    exit 1
fi
echo 'Memory diagnostics passed; see results/memory.log'
