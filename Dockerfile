FROM debian:trixie-slim AS dev
RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc libc6-dev libncurses-dev make cppcheck python3-pyte \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /app

FROM dev AS build
COPY . .
RUN make install DESTDIR=/out

FROM debian:trixie-slim
RUN apt-get update && apt-get install -y --no-install-recommends libncursesw6 ncurses-term \
    && rm -rf /var/lib/apt/lists/*
COPY --from=build /out/ /
ENV TERM=xterm-256color LANG=C.UTF-8
USER nobody
ENTRYPOINT ["life"]
