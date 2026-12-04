#!/bin/sh
set -eu
docker compose build tools
docker compose run --rm --no-deps tools tests/smoke.py
restore_database() {
    docker compose start postgres >/dev/null
}
trap restore_database EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
docker compose stop postgres
docker compose run --rm --no-deps tools tests/smoke.py --database-down
docker compose start postgres
docker compose run --rm --no-deps tools tests/smoke.py --recovery
trap - EXIT INT TERM
