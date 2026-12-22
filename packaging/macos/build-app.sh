#!/usr/bin/env bash
# Builds the macOS application, LCDHost.app, from a built LCDHost.app folder
# (bin/ with everything, as CMake leaves it), then its zip archive.
#   Contents/MacOS       LCDHost and WebKitServer
#   Contents/Frameworks  Qt, the libraries the plugins share, libusb, hidapi
#   Contents/PlugIns     the LCDHost plugins, and Qt's in their folders
#   Contents/Resources   the icon and the layouts LCDHost installs on first run
#   Contents/translations  Qt's own texts, where main.cpp looks for them
# The bundle is signed ad hoc only: there is no Apple developer account, so
# macOS asks to confirm the first opening (README.md says how).
# Usage: packaging/macos/build-app.sh <LCDHost.app> <version> <output dir>
#        <libusb and hidapi prefix> <minimum macOS version>
# Needs macdeployqt of the Qt used for the build in PATH.
set -euo pipefail

build=$(cd "$1" && pwd)
version=$2
mkdir -p "$3"
out=$(cd "$3" && pwd)
deps=$(cd "$4" && pwd)
minos=$5
src=$(cd "$(dirname "$0")/../.." && pwd)

app="$out/LCDHost.app"
contents="$app/Contents"
rm -rf "$app"
mkdir -p "$contents/MacOS" "$contents/Frameworks" "$contents/PlugIns" \
    "$contents/Resources" "$contents/translations"

cp "$build/bin/LCDHost" "$build/bin/WebKitServer" "$contents/MacOS/"
# lh_* are the libraries that plugins share, LH_* the plugins.
cp "$build"/bin/liblh_*.dylib "$contents/Frameworks/"
cp "$build"/bin/libLH_*.dylib "$contents/PlugIns/"
# Under the names the plugins were linked to (their install names).
cp -L "$deps/lib/libusb-1.0.0.dylib" "$deps/lib/libhidapi.0.dylib" "$contents/Frameworks/"
chmod u+w "$contents"/Frameworks/*.dylib

sed -e "s/@VERSION@/$version/g" -e "s/@MINOS@/$minos/g" \
    "$src/packaging/macos/Info.plist" > "$contents/Info.plist"
cp "$src/applications/LCDHost/images/LCDHost.icns" "$contents/Resources/"
if [ -d "$build/layouts" ]; then
    cp -a "$build/layouts" "$contents/Resources/layouts"
else
    cp -a "$src/layouts" "$contents/Resources/layouts"
fi

qt_translations=$(qmake -query QT_INSTALL_TRANSLATIONS)
for lang in de es fr; do
    cp "$qt_translations/qtbase_$lang.qm" "$contents/translations/qt_$lang.qm"
done

# Qt, its plugins and Qt WebEngine. The plugins and the libraries are
# loaded at run time: name them so that the Qt modules only they use (Qt
# WebSockets, Qt Serial Port, Qt D-Bus...) are deployed too.
executables=(-executable="$contents/MacOS/WebKitServer")
for lib in "$contents"/Frameworks/liblh_*.dylib "$contents"/PlugIns/libLH_*.dylib; do
    executables+=(-executable="$lib")
done
macdeployqt "$app" "${executables[@]}" -libpath="$contents/Frameworks" -verbose=1

# The rpaths of the build (the Qt and dependency folders of the build
# machine) go: CMake gave each binary its rpaths in the bundle.
while IFS= read -r -d '' file; do
    for rpath in $(otool -l "$file" | awk '$1 == "path" && $2 ~ /^\// { print $2 }'); do
        install_name_tool -delete_rpath "$rpath" "$file"
    done
done < <(find "$contents/MacOS" "$contents/Frameworks" "$contents/PlugIns" -maxdepth 1 -type f \
    \( -name '*.dylib' -o -perm -u+x \) -print0)

# The offscreen platform, to run without a display (tests). Qt's plugins
# find the frameworks from Contents/PlugIns/<kind>.
qt_plugins=$(qmake -query QT_INSTALL_PLUGINS)
offscreen="$contents/PlugIns/platforms/libqoffscreen.dylib"
cp "$qt_plugins/platforms/libqoffscreen.dylib" "$offscreen"
chmod u+w "$offscreen"
for rpath in $(otool -l "$offscreen" | awk '$1 == "path" { print $2 }'); do
    install_name_tool -delete_rpath "$rpath" "$offscreen"
done
install_name_tool -add_rpath @loader_path/../../Frameworks "$offscreen"

# Nothing may still point into the build machine.
leftovers=$(find "$contents" -type f \( -name '*.dylib' -o -perm -u+x \) -print0 |
    xargs -0 otool -L 2>/dev/null | grep -E '^[[:space:]]+/(Users|opt|private|tmp)/' || true)
if [ -n "$leftovers" ]; then
    echo "error: libraries outside the bundle:" >&2
    echo "$leftovers" >&2
    exit 1
fi

# macdeployqt and install_name_tool break the signatures; Apple silicon
# runs signed code only.
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"

archive="$out/LCDHost-$version-macos.zip"
rm -f "$archive"
# ditto keeps the symbolic links of the frameworks, which zip would copy.
(cd "$out" && ditto -c -k --sequesterRsrc --keepParent LCDHost.app "$archive")
ls -l "$archive"
