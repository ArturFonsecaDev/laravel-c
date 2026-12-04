FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
    wrk python3 python3-psycopg2 ca-certificates \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /work
ENTRYPOINT ["python3"]
