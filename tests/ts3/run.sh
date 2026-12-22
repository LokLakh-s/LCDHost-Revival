#!/usr/bin/env bash
# Runs LCDHost against a fake TeamSpeak 3 ClientQuery server
# (tests/ts3/fake_clientquery.py) and checks what the LH_TS3 plugin sends:
# with an API key (TeamSpeak 3.1.3 and later), then without the key the
# client asks for. Linux only.
# Usage: tests/ts3/run.sh <path to LCDHost.app/bin>
set -u

BIN_DIR=$(cd "$1" && pwd)
SRC_DIR=$(cd "$(dirname "$0")/../.." && pwd)
KEY="ABCD-1234-EFGH-5678"

WORK=$(mktemp -d)
LCDHOST_PID=
cleanup() {
    [ -n "$LCDHOST_PID" ] && kill "$LCDHOST_PID" 2>/dev/null
    rm -rf "$WORK"
}
trap cleanup EXIT

export HOME="$WORK/home"
export XDG_CONFIG_HOME="$HOME/.config"
export QT_QPA_PLATFORM=offscreen
mkdir -p "$HOME/Documents/LCDHost" "$HOME/.config/Link Data"
if [ ! -d "$BIN_DIR/../layouts" ]; then
    cp -r "$SRC_DIR/layouts" "$HOME/Documents/LCDHost/"
fi

# run <name> [key]: one LCDHost run against the fake server.
run() {
    local name=$1 key=${2:-}
    local log="$WORK/$name.log" ready="$WORK/$name.ready" args=()
    {
        echo '[plugins]'
        echo 'libLH_TS3.so.1.0\enabled=true'
        # The settings of a plugin, as LCDHost stores them (8: lh_type_string).
        if [ -n "$key" ]; then
            echo 'libLH_TS3.so.1.0\setupitems\API%20Key\type=8'
            echo "libLH_TS3.so.1.0\\setupitems\\API%20Key\\value=$key"
        fi
    } > "$HOME/.config/Link Data/LCDHost.conf"
    [ -n "$key" ] && args=(--key "$key")

    python3 "$SRC_DIR/tests/ts3/fake_clientquery.py" "${args[@]}" --timeout 60 --ready "$ready" \
        > "$WORK/$name.server" 2>&1 &
    local server=$!
    for _ in $(seq 50); do [ -e "$ready" ] && break; sleep 0.1; done
    (cd / && exec "$BIN_DIR/LCDHost" > "$log" 2>&1) &
    LCDHOST_PID=$!
    wait "$server"
    local status=$?
    kill "$LCDHOST_PID" 2>/dev/null
    wait "$LCDHOST_PID" 2>/dev/null
    LCDHOST_PID=
    cat "$WORK/$name.server"
    if [ "$status" -ne 0 ]; then
        echo "--- LCDHost log ($name) ---"
        grep -E "TS3|TeamSpeak" "$log" | head -n 40
        return 1
    fi
    LOG=$log
}

failed=0
run with-key "$KEY" || failed=1
if run without-key; then
    if ! grep -qF "TeamSpeak refused the connection: 1796" "$LOG"; then
        echo "FAIL: the refused connection was not logged"
        failed=1
    fi
else
    failed=1
fi
[ "$failed" -eq 0 ] && echo "OK: the TeamSpeak plugin talks ClientQuery as expected"
exit "$failed"
