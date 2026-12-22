#!/usr/bin/env bash
# Builds libusb and hidapi for macOS from their sources at pinned versions
# (checked by SHA-256; the libusb archive was checked once against the
# signature of its maintainer, with the keys of libusb's KEYS file), for
# both Apple silicon and Intel and for the oldest macOS that the Qt of the
# build supports. Homebrew's would only run on the macOS of the machine that
# built them.
# Usage: packaging/macos/build-deps.sh <prefix> <minimum macOS version>
# Then build LCDHost with PKG_CONFIG_PATH=<prefix>/lib/pkgconfig.
set -euo pipefail

mkdir -p "$1"
prefix=$(cd "$1" && pwd)
export MACOSX_DEPLOYMENT_TARGET=$2
archs=(arm64 x86_64)

LIBUSB_URL=https://github.com/libusb/libusb/releases/download/v1.0.30/libusb-1.0.30.tar.bz2
LIBUSB_SHA256=fea36f34f9156400209595e300840767ab1a385ede1dc7ee893015aea9c6dbaf
HIDAPI_URL=https://github.com/libusb/hidapi/archive/refs/tags/hidapi-0.15.0.tar.gz
HIDAPI_SHA256=5d84dec684c27b97b921d2f3b73218cb773cf4ea915caee317ac8fc73cef8136

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

fetch() {
    local url=$1 sha256=$2 file="$work/$(basename "$1")"
    curl -sSfL -o "$file" "$url"
    echo "$sha256  $file" | shasum -a 256 -c --quiet -
    tar -C "$work" -xf "$file"
}

fetch "$LIBUSB_URL" "$LIBUSB_SHA256"
arch_flags=$(printf -- '-arch %s ' "${archs[@]}")
(cd "$work/libusb-1.0.30" &&
    ./configure --prefix="$prefix" --disable-static --disable-dependency-tracking \
        CFLAGS="$arch_flags -O2" LDFLAGS="$arch_flags" > /dev/null &&
    make -j"$(sysctl -n hw.ncpu)" > /dev/null &&
    make install > /dev/null)
# Found through the rpath of the plugins, in Contents/Frameworks.
install_name_tool -id @rpath/libusb-1.0.0.dylib "$prefix/lib/libusb-1.0.0.dylib"

fetch "$HIDAPI_URL" "$HIDAPI_SHA256"
cmake -S "$work/hidapi-hidapi-0.15.0" -B "$work/hidapi-build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix" \
    -DCMAKE_OSX_ARCHITECTURES="$(IFS=';'; echo "${archs[*]}")" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET" \
    -DHIDAPI_BUILD_HIDTEST=OFF > /dev/null
cmake --build "$work/hidapi-build" > /dev/null
cmake --install "$work/hidapi-build" > /dev/null

for lib in "$prefix"/lib/libusb-1.0.0.dylib "$prefix"/lib/libhidapi.*.dylib; do
    [ -L "$lib" ] && continue
    echo "$(basename "$lib"): $(lipo -archs "$lib"), $(otool -D "$lib" | tail -n 1)"
done
