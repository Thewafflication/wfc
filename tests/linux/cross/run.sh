#!/bin/sh
# Runs a Linux program made from Cross.vbp on another system (REQ-0335).
# usage: run.sh <program>
set -e
if [ -z "${DISPLAY-}" ]; then
    exec xvfb-run -a -s '-screen 0 1280x1024x24 -noreset' sh "$0" "$1"
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp "$1" "$work/cross"
chmod +x "$work/cross"
timeout 60 "$work/cross"
tr -d '\r' <"$work/out.txt" | diff - "$(dirname "$0")/expected.txt"
echo "ok: $1"
