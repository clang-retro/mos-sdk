#!/bin/sh
# Build the pce-cd tests as CD images and boot them in MAME with the open
# System Card of the SDK. Each test writes "TestPass" or "TestFail" to $3F00.
#
#   PREFIX=... tests/pce-cd/run-tests.sh
#
#   PREFIX  the toolchain directory, with the SDK installed
#   OUT     output directory (default: ./tests-out/pce-cd)
#   MAME    the MAME program (default: mame, then /usr/games/mame)
set -e
: "${PREFIX:?set PREFIX}"
here=$(cd "$(dirname "$0")" && pwd)
OUT=${OUT:-$PWD/tests-out/pce-cd}
mkdir -p "$OUT"
bin=$PREFIX/bin
card=$PREFIX/share/pce-cd/opencard.pce
MAME=${MAME:-$(command -v mame || echo /usr/games/mame)}
pass=0 fail=0

# Write a 4 second, 440 Hz, 44.1 kHz stereo WAVE file for the audio track.
python3 - "$OUT/tone.wav" <<'PY'
import math, struct, sys, wave
with wave.open(sys.argv[1], "wb") as w:
    w.setnchannels(2)
    w.setsampwidth(2)
    w.setframerate(44100)
    w.writeframes(b"".join(
        struct.pack("<hh", s, s) for s in
        (int(8000 * math.sin(2 * math.pi * 440 * i / 44100))
         for i in range(44100 * 4))))
PY

for src in "$here"/*.c; do
  name=$(basename "$src" .c)
  img=$OUT/$name
  if ! "$bin/mos-pce-cd-clang" -Os -Wall -Werror "$src" -o "$img.cue" \
      2>"$img.log"; then
    echo "FAIL build $name"
    sed 's/^/    /' "$img.log"
    fail=$((fail + 1))
    continue
  fi
  # The audio tests get an audio track after the data track.
  case $name in
  *audio*)
    "$bin/pce-mkcd" -q --cue "$img.cue" --audio "$OUT/tone.wav" \
      "$img.iso" "$img.cue.elf" >>"$img.log" 2>&1 ;;
  esac
  result=$(cd "$OUT" && timeout 300 "$MAME" pce -cart "$card" \
      -cdrom "$img.cue" -video none -sound none -nothrottle -skip_gameinfo \
      -cfg_directory "$OUT/cfg" -nvram_directory "$OUT/nvram" \
      -snapshot_directory "$OUT/snap" \
      -autoboot_script "$here/check.lua" 2>&1 | sed -n 's/^RESULT: //p')
  case $result in
  "TestPass "*)
    echo "PASS $name"
    pass=$((pass + 1)) ;;
  *)
    echo "FAIL run $name: ${result:-no result}"
    fail=$((fail + 1)) ;;
  esac
done

echo "== $pass passed, $fail failed"
[ "$fail" -eq 0 ]
