# Use a modern LTS Ubuntu base image
FROM ubuntu:22.04

# Prevent tzdata and apt from throwing interactive prompts during dependency pulls
ENV DEBIAN_FRONTEND=noninteractive

# 1. Install all fundamental compilation tools required for native C++ and vcpkg
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    curl \
    zip \
    unzip \
    tar \
    pkg-config \
    ninja-build \
    && rm -rf /var/lib/apt/lists/*

# 2. Clone and Bootstrap Microsoft's vcpkg package manager
ENV VCPKG_ROOT=/opt/vcpkg
RUN git clone https://github.com/microsoft/vcpkg.git $VCPKG_ROOT \
    && $VCPKG_ROOT/bootstrap-vcpkg.sh -disableMetrics

# 3. Setup Working Directory
WORKDIR /usr/src/flux

# 4. Copy ONLY the vcpkg manifest first and pre-install dependencies
# This is a critical Docker caching optimization so you don't rebuild gRPC every time you modify C++ source code!
COPY vcpkg.json .
RUN $VCPKG_ROOT/vcpkg install --x-manifest-root=.

# 5. Copy the rest of the application files
COPY . .

# 6. Build the C++ project using the VCPKG injected CMake standard toolchain
RUN cmake -B build -S . "-DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DCMAKE_BUILD_TYPE=Release
RUN cmake --build build --config Release

# 7. Expose Master's inbound RPC and WebSocket listener ports
EXPOSE 8081
EXPOSE 3000

# 8. Command executes the master by default (overridden by compose for workers)
CMD ["./build/master_grpc"]
