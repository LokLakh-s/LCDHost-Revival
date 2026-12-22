#!/usr/bin/env bash
# Headless smoke test of the macOS application, as run.sh does elsewhere:
# start LCDHost.app with the default layout and the core plugins enabled,
# then check that it neither crashes nor fails to load them.
# macOS keeps the settings in the preferences of the user and the data in
# their Documents folder whatever HOME says: this test replaces both, so it
# only runs on a throwaway machine (the CI's, where CI=true).
# Usage: tests/smoke/run-macos.sh <LCDHost.app> [seconds]
set -u

APP=$(cd "$1" && pwd)
DURATION=${2:-20}
# As in run.sh; TS3 and UsbDisplay also check that the bundle carries the
# Qt modules that only plugins use.
PLUGINS="Bar Decor Dial Graph Image Text VirtualLCD Lg160x43 Lg320x240 LgBacklight NowPlaying TS3 NetworkDisplay UsbDisplay"
DOMAIN=se.linkdata.LCDHost
DATA="$HOME/Documents/LCDHost"

if [ "${CI:-}" != true ]; then
    echo "error: this test replaces the LCDHost settings and Documents/LCDHost of the user; run it with CI=true on a throwaway machine" >&2
    exit 2
fi

defaults delete "$DOMAIN" > /dev/null 2>&1
rm -rf "$DATA"
# QSettings turns the key plugins/libLH_Text/enabled into plugins.libLH_Text.enabled.
for p in $PLUGINS; do
    defaults write "$DOMAIN" "plugins.libLH_$p.enabled" -bool true
done

LOG=$(mktemp)
trap 'rm -f "$LOG"' EXIT
# Qt logs to the unified log, not to stderr, when it is not on a terminal.
export QT_FORCE_STDERR_LOGGING=1
export QT_QPA_PLATFORM=offscreen
# Set by the CI for its Qt: LCDHost must find its own.
unset QT_PLUGIN_PATH
# Started from an unrelated directory so library lookup cannot rely on it.
cd /
"$APP/Contents/MacOS/LCDHost" > "$LOG" 2>&1 &
pid=$!
sleep "$DURATION"

failed=0
if kill -0 "$pid" 2> /dev/null; then
    kill "$pid"
    wait "$pid" 2> /dev/null
else
    wait "$pid"
    echo "FAIL: LCDHost exited early with status $?"
    failed=1
fi
for p in $PLUGINS; do
    if ! grep -q "\"LH_$p\" loaded with" "$LOG"; then
        echo "FAIL: plugin LH_$p did not load"
        failed=1
    fi
done
if [ ! -f "$DATA/layouts/g19-default/g19-default.xml" ]; then
    echo "FAIL: default layout not installed"
    failed=1
fi
if ! grep -q "Loading</span> Complete" "$LOG"; then
    echo "FAIL: default layout did not load"
    failed=1
fi
if [ "$failed" -ne 0 ]; then
    echo "--- relevant log lines ---"
    grep -vE 'nbsp|setParent|propagateSizeHints' "$LOG" | head -n 80
    exit 1
fi
echo "OK: LCDHost ran ${DURATION}s and loaded: $PLUGINS"
