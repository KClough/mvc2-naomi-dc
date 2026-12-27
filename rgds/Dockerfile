# cross-compiles to 32-bit ARM (Debian 13: glibc 2.41, Mesa 25) on any machine; the same Debian packages become rt/
FROM debian:trixie-slim
RUN dpkg --add-architecture armhf && apt-get update -qq && apt-get install -y -qq --no-install-recommends \
    crossbuild-essential-armhf cmake ninja-build pkg-config python3 wget ca-certificates file patchelf patch \
    libdrm-dev:armhf libgbm-dev:armhf libegl-dev:armhf libgl-dev:armhf libgles-dev:armhf libasound2-dev:armhf \
    libudev-dev:armhf libgl1:armhf libegl1:armhf libegl-mesa0:armhf libgl1-mesa-dri:armhf libgbm1:armhf \
    >/dev/null && rm -rf /var/lib/apt/lists/*
