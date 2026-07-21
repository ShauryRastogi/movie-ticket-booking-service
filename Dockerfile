FROM gcc:13 AS builder

RUN apt-get update && apt-get install -y cmake git && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY CMakeLists.txt .
COPY include/ include/
COPY src/ src/
COPY tests/ tests/

RUN mkdir build && cd build \
    && cmake .. -DCMAKE_BUILD_TYPE=Release \
    && make -j$(nproc)

# Run tests during the build to catch issues early
RUN cd build && ctest --output-on-failure

# --- Runtime stage ---
FROM debian:bookworm-slim

COPY --from=builder /app/build/ticket_booking /usr/local/bin/ticket_booking

ENTRYPOINT ["ticket_booking"]
