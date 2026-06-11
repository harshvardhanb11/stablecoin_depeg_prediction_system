FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    ca-certificates \
    cmake \
    libcurl4-openssl-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build \
    && ctest --test-dir build --output-on-failure \
    && ./build/StablecoinTracker --sample \
    && ./build/StablecoinTracker --replay=data/sample_replay.csv --threshold=0.30 \
    && ./build/StablecoinBenchmark

CMD ["./build/StablecoinTracker", "--sample"]
