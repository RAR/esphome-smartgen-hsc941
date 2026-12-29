#!/usr/bin/env bash
# Builds the hub against stub headers (ASan + UBSan) and runs it against a fake
# gateway in both TCP framings. Needs g++ and python3; no ESP toolchain.
set -euo pipefail
cd "$(dirname "$0")"
SRC=../../components/smartgen_hsc941
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"; [ -n "${SP:-}" ] && kill "$SP" 2>/dev/null || true' EXIT

# The ignition-module component includes the hub by its ESPHome path.
mkdir -p "$OUT/inc/esphome"
ln -s "$(realpath ../../components)" "$OUT/inc/esphome/components"

g++ -std=gnu++17 -g -fsanitize=address,undefined -Wall -Istubs -I"$SRC" -I"$SRC/../speeduino_modbus" -I"$OUT/inc" \
    test_hub.cpp "$SRC/smartgen_hsc941.cpp" "$SRC/../speeduino_modbus/speeduino_modbus.cpp" -o "$OUT/test_hub"

status=0

# The charger sequencing rule is plain C++: no gateway needed.
GC=../../components/genset_charger
g++ -std=gnu++17 -g -fsanitize=address,undefined -Wall -I"$GC" \
    test_sequencer.cpp "$GC/charge_sequencer.cpp" "$GC/charger_link.cpp" "$GC/charger_core.cpp" -o "$OUT/test_sequencer"
echo "== sequencer =="
"$OUT/test_sequencer" | tail -1 || status=1

port=15020
for mode in tcp rtu; do
  port=$((port + 1))
  python3 fake_gateway.py "$mode" "$port" &
  SP=$!
  sleep 0.3
  echo "== $mode =="
  if ! timeout 120 "$OUT/test_hub" "$port" "$mode" 2>"$OUT/$mode.log" | tail -1; then
    status=1
    tail -20 "$OUT/$mode.log"
  fi
  kill "$SP" 2>/dev/null || true
  wait "$SP" 2>/dev/null || true
  SP=
done
exit $status
