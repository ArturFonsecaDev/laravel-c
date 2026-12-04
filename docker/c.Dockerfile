FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential pkg-config libevent-dev libpq-dev libjson-c-dev ca-certificates \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY Makefile ./
COPY src/ src/
COPY routes/ routes/
COPY app/ app/
COPY tests/ tests/
RUN make test && make && \
    { cc --version; pkg-config --modversion libevent libpq json-c; \
      dpkg-query -W; } > /app/build-info.txt

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
    libevent-2.1-7 libpq5 libjson-c5 curl \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=build /app/artisan /app/artisan
COPY --from=build /app/build-info.txt /usr/local/share/laravel-c-build.txt
USER 10001:10001
EXPOSE 8080
ENTRYPOINT ["./artisan"]
CMD ["serve"]
