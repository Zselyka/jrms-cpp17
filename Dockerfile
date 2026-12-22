# syntax=docker/dockerfile:1

# ==============================================================================
# Stage 1: C++17 Builder & Unit Test Gate (multi-arch: linux/arm64 & linux/amd64)
# ==============================================================================
FROM alpine:3.21 AS builder

RUN apk add --no-cache g++ make

WORKDIR /src
COPY Makefile ./
COPY include ./include
COPY src ./src
COPY tests ./tests

# Compile with strict C++17 flags (-Wall -Wextra -Wpedantic) and gate on unit tests.
RUN make all test

# ==============================================================================
# Stage 2: Minimal Non-Root Alpine Runtime
# ==============================================================================
FROM alpine:3.21 AS runtime

RUN apk add --no-cache libstdc++ python3 \
    && adduser -D -H -u 10001 jrms

WORKDIR /app
COPY --from=builder /src/jrms /usr/local/bin/jrms
COPY data ./data
COPY scripts ./scripts

USER jrms

ENTRYPOINT ["jrms"]
CMD ["--jobs", "data/sample_jobs.csv", "--resumes", "data/sample_resumes.csv", "--out", "/tmp/top10_per_job.csv", "--top", "5", "--json-bench", "/tmp/bench.json"]
