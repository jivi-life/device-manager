FROM ubuntu:latest
RUN apt-get update && apt-get install -y \
    git \
    build-essential \
    software-properties-common \
    gcc \
    g++ \
    cmake \
    pkg-config \
    libsystemd-dev \
    && rm -rf /var/lib/apt/lists/*
RUN git clone https://github.com/Kistler-Group/sdbus-cpp.git && \
    cd sdbus-cpp && \
    mkdir build && \
    cd build && \
    cmake .. -DCMAKE_BUILD_TYPE=Release && \
    cmake --build . && \
    cmake --build . --target install && \
    ldconfig
WORKDIR /workspace