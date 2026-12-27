FROM debian:bookworm-slim AS dependencies
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    g++ pkg-config qt6-base-dev libcpp-httplib-dev && rm -rf /var/lib/apt/lists/*

FROM dependencies AS build
WORKDIR /src
COPY src/ src/
COPY include/ include/
COPY tests/store_test.cpp tests/store_test.cpp
RUN g++ -std=c++17 -O2 -fPIC -DQT_NO_KEYWORDS -Iinclude tests/store_test.cpp src/store.cpp \
    -o /tmp/store-test $(pkg-config --cflags --libs Qt6Core) && /tmp/store-test
RUN g++ -std=c++17 -O2 -fPIC -pthread -DQT_NO_KEYWORDS -Iinclude src/server.cpp src/store.cpp \
    -o /usr/local/bin/store-server $(pkg-config --cflags --libs Qt6Core cpp-httplib)

FROM debian:bookworm-slim
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    libqt6core6 libcpp-httplib0.11 tzdata && rm -rf /var/lib/apt/lists/* \
    && mkdir -p /app/data && chown 10001:10001 /app/data
WORKDIR /app
COPY --from=build /usr/local/bin/store-server /usr/local/bin/
COPY web/index.html web/index.html
USER 10001:10001
EXPOSE 8080
ENV PORT=8080
CMD ["store-server"]
