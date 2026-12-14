FROM gcc:14-bookworm AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    libncurses-dev \
    make \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY Makefile ./
COPY include ./include
COPY src ./src
COPY tests ./tests
COPY patterns ./patterns
COPY Motif.txt ./

RUN make all && make test

FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    libncurses6 \
    ncurses-term \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=builder /app/bin/game_of_life /app/bin/game_of_life
COPY --from=builder /app/bin/test_engine /app/bin/test_engine
COPY --from=builder /app/patterns /app/patterns
COPY --from=builder /app/Motif.txt /app/Motif.txt

ENV TERM=xterm-256color

ENTRYPOINT ["./bin/game_of_life"]
