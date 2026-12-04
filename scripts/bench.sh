#!/bin/sh
set -eu
mkdir -p results/environment
docker compose build tools
docker compose config > results/environment/compose.yaml
docker version > results/environment/docker.txt
docker info > results/environment/docker-info.txt
docker compose --profile tools config --images | sort -u | xargs docker image inspect > results/environment/images.json
docker compose exec -T c cat /usr/local/share/laravel-c-build.txt > results/environment/c-build.txt
docker compose exec -T laravel php --version > results/environment/php.txt
docker compose exec -T laravel php artisan --version > results/environment/laravel.txt
docker compose exec -T laravel cat /app/composer.lock > results/environment/composer.lock
docker compose exec -T laravel sh -c 'dpkg-query -W' > results/environment/php-packages.txt
docker compose exec -T postgres postgres --version > results/environment/postgres.txt
docker compose exec -T gateway nginx -V > results/environment/nginx.txt 2>&1
docker compose run --rm --no-deps tools tests/smoke.py --recovery
docker compose run --rm --no-deps --user "$(id -u):$(id -g)" \
    -e BENCH_DURATION="${BENCH_DURATION:-30}" \
    -e BENCH_WARMUP="${BENCH_WARMUP:-10}" \
    -e BENCH_REPETITIONS="${BENCH_REPETITIONS:-3}" \
    tools scripts/bench.py
