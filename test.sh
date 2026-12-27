#!/bin/sh
set -eu
cd "$(dirname "$0")"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
cp generate.py architecture.py esp32-pinout-reference.json "$out/"
python3 "$out/generate.py"
node firmware/tests/debug_page_test.js
t=firmware/tests
for f in "$t"/*_test.cpp; do
    case "$f" in
      */battery_monitor_test.cpp) include=battery_stub ;;
      */shield_connection_test.cpp|*/serial_limits_test.cpp) include=shield_stub ;;
      */settings_store_test.cpp) include=storage_stub ;;
      */ota_recovery_test.cpp) include=recovery_stub ;;
      *) include=. ;;
    esac
    echo "$f"
    "${CXX:-c++}" -std=c++17 -include cstddef -I"$t/$include" -I"$t" "$f" -o "$out/check"
    "$out/check"
done
