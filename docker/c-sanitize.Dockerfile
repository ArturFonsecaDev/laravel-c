FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential pkg-config libevent-dev libpq-dev libjson-c-dev curl \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY Makefile ./
COPY src/ src/
COPY routes/ routes/
COPY app/ app/
COPY tests/ tests/
RUN make test && make test-sanitize && make CFLAGS="-O1 -g -std=c11 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer" LDFLAGS="-fsanitize=address,undefined"
USER 10001:10001
ENTRYPOINT ["./artisan"]
CMD ["serve"]
