# Search engine build/runtime image (C++17 + MongoDB C++ driver) using vcpkg
FROM ubuntu:22.04

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake git curl pkg-config ca-certificates \
    zip unzip tar ninja-build \
  && rm -rf /var/lib/apt/lists/*

# --- vcpkg (MongoDB C++ driver) ---
ENV VCPKG_ROOT=/opt/vcpkg
RUN git clone https://github.com/microsoft/vcpkg.git ${VCPKG_ROOT} \
 && ${VCPKG_ROOT}/bootstrap-vcpkg.sh -disableMetrics \
 && ${VCPKG_ROOT}/vcpkg install mongo-cxx-driver --triplet x64-linux

# Ensure runtime can find shared libs from vcpkg
ENV LD_LIBRARY_PATH=${VCPKG_ROOT}/installed/x64-linux/lib:${LD_LIBRARY_PATH}

WORKDIR /app

# Copy only what is needed for building (faster rebuilds)
COPY CMakeLists.txt /app/CMakeLists.txt
COPY include /app/include
COPY src /app/src

# Build with vcpkg toolchain
RUN cmake -S . -B build \
      -DCMAKE_BUILD_TYPE=Release \
      -DIR_WITH_MONGO=ON \
      -DCMAKE_TOOLCHAIN_FILE=${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake \
 && cmake --build build -j \
 && cp build/ir_indexer build/ir_search_cli build/ir_web /usr/local/bin/

CMD ["bash", "-lc", "echo 'Use docker compose services: indexer/web/cli' && sleep infinity"]
