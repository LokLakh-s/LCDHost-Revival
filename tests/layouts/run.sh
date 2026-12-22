#!/usr/bin/env bash
# Layout round trip: LCDHost loads each layout of layouts/ and tests/LH_*/
# headless with every plugin enabled, and saves it (LCDHOST_TEST_SAVE_LAYOUT);
# then it loads that copy and saves it again. compare.py checks that the
# first save lost or changed nothing and that the second one is identical.
# Usage: tests/layouts/run.sh <LCDHost.app/bin> [parallel runs] [output dir]
# The output dir receives, for each layout that fails, the saved copies,
# their setup item lists (*.items) and the log.
set -u

BIN_DIR=$(cd "$1" && pwd)
JOBS=${2:-4}
OUT=${3:-}
[ -z "$OUT" ] || { mkdir -p "$OUT" && OUT=$(cd "$OUT" && pwd); }
SRC_DIR=$(cd "$(dirname "$0")/../.." && pwd)
WORK=$(mktemp -d) || exit 1
trap 'rm -rf "$WORK"' EXIT

PLUGINS=$(cd "$BIN_DIR" && ls libLH_*.so.1.0.0 | sed 's/^lib//; s/\.so\.1\.0\.0$//' | paste -sd, -)

# save <home> <layout> <output>: runs LCDHost in its own home on <layout>.
save() {
    local home=$1
    mkdir -p "$home/Documents/LCDHost" "$home/.config/Link Data"
    {
        echo '[plugins]'
        for p in ${PLUGINS//,/ }; do echo "lib$p.so.1.0\\enabled=true"; done
    } > "$home/.config/Link Data/LCDHost.conf"
    (cd / && HOME=$home XDG_CONFIG_HOME=$home/.config QT_QPA_PLATFORM=offscreen \
        LCDHOST_TEST_SAVE_LAYOUT=$3 timeout 90 "$BIN_DIR/LCDHost" "$2" >> "$home/lcdhost.log" 2>&1)
}

# keep <dir> <home>: copies the files of a failed layout to the output dir.
keep() {
    [ -n "$OUT" ] || return 0
    local dest="$OUT/$(basename "$1")"
    mkdir -p "$dest"
    cp "$1"/*.save* "$1.diff" "$2/lcdhost.log" "$dest/" 2>/dev/null
    return 0
}

# check <layout>: the round trip of one layout, in a copy of its folder.
check() {
    local layout=$1 name dir home
    name=${layout#"$SRC_DIR"/}
    dir="$WORK/$(echo "$name" | tr '/' '_')"
    home="$dir.home"
    cp -r "$(dirname "$layout")" "$dir"
    local base="$dir/$(basename "$layout" .xml)"
    save "$home" "$dir/$(basename "$layout")" "$base.save1.xml"
    if [ ! -s "$base.save1.xml" ]; then
        echo "FAIL: $name: not saved"
        grep -iE 'warning|error|fail|test:' "$home/lcdhost.log" | head -n 20
        keep "$dir" "$home"
        return 1
    fi
    save "$home" "$base.save1.xml" "$base.save2.xml"
    if [ ! -s "$base.save2.xml" ]; then
        echo "FAIL: $name: the saved copy did not save again"
        grep -iE 'warning|error|fail|test:' "$home/lcdhost.log" | head -n 20
        keep "$dir" "$home"
        return 1
    fi
    if ! python3 "$SRC_DIR/tests/layouts/compare.py" "$layout" "$base.save1.xml" \
            "$base.save2.xml" "$PLUGINS" > "$dir.diff"; then
        echo "FAIL: $name"
        cat "$dir.diff"
        keep "$dir" "$home"
        return 1
    fi
    if grep -q 'test: instances without a plugin object' "$home/lcdhost.log"; then
        echo "FAIL: $name: some instances never got their plugin object"
        grep 'test: instances without' "$home/lcdhost.log"
        keep "$dir" "$home"
        return 1
    fi
    echo "OK: $name"
}
export -f save keep check
export BIN_DIR SRC_DIR WORK PLUGINS OUT

# Layouts are the XML files that start with an instance (tests/ also holds
# DataViewer data maps).
find "$SRC_DIR/layouts" "$SRC_DIR"/tests/LH_* -name '*.xml' | sort |
    while read -r f; do grep -q '^<instance' <(sed -n 2p "$f") && echo "$f"; done > "$WORK/list"
count=$(wc -l < "$WORK/list")
[ "$count" -gt 0 ] || { echo "FAIL: no layout found"; exit 1; }

failed=$(tr '\n' '\0' < "$WORK/list" | xargs -0 -n 1 -P "$JOBS" bash -c 'check "$0"' | tee /dev/stderr | grep -c '^FAIL')
if [ "$failed" -ne 0 ]; then
    echo "$failed of $count layouts failed the round trip"
    exit 1
fi
echo "OK: $count layouts loaded and saved twice without a change"
