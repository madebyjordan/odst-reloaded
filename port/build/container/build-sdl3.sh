#!/usr/bin/env bash
# Run from the unpacked SDL release. Use the image's libudev at runtime via
# dlopen, with just the development header and linker symlink at build time.
set -eu
prefix=$1
dpkg-deb -x udev.deb udev
ln -s /usr/lib/x86_64-linux-gnu/libudev.so.1 udev/usr/lib/x86_64-linux-gnu/libudev.so.1
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel \
    -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_C_FLAGS="-I$PWD/udev/usr/include" -DCMAKE_LIBRARY_PATH="$PWD/udev/usr/lib/x86_64-linux-gnu" \
    -DSDL_STATIC=ON -DSDL_SHARED=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF \
    -DSDL_UNIX_CONSOLE_BUILD=ON -DSDL_AUDIO=OFF -DSDL_VIDEO=OFF -DSDL_RENDER=OFF -DSDL_GPU=OFF \
    -DSDL_CAMERA=OFF -DSDL_DIALOG=OFF -DSDL_JOYSTICK=ON -DSDL_HIDAPI=ON -DSDL_HIDAPI_LIBUSB=OFF \
    -DSDL_LIBUDEV=ON -DSDL_VIRTUAL_JOYSTICK=ON
# These optional backends must not silently disappear from a packaged build.
config=build/include-config-minsizerel/build_config/SDL_build_config.h
grep -q '^#define SDL_JOYSTICK_HIDAPI 1' "$config"
grep -q '^#define SDL_JOYSTICK_LINUX 1' "$config"
grep -q '^#define SDL_UDEV_DYNAMIC "libudev.so.1"' "$config"
cmake --build build --target SDL3-static --parallel 1
mkdir -p "$prefix/include" "$prefix/lib"
cp -r include/SDL3 "$prefix/include/"
cp build/libSDL3.a "$prefix/lib/"
cp LICENSE.txt "$prefix/"
