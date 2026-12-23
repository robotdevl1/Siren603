#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 robotdevl1
# Supermodel's pictures of a drive (sm_drive.py) beside ours at the same places.
#   tools/dev/sm_pairs.sh LOG SM_SHOTS PRESSES_FILE OUT [OPTIONS..]   -> OUT/pFRAME.png (Supermodel | ours)
# OPTIONS: siren603_headless's, as --hold-health 16390 for case3.press
set -euo pipefail
[ $# -ge 4 ] || { sed -n '4,7p' "$0"; exit 2; }
log=$1 sm=$2 presses=$3 out=$4; shift 4
mkdir -p "$out/ours" "$out/save"; rm -f "$out"/p*.png "$out"/ours/f*.png
# "SM-frame our-frame", a place once only (our frame stands still after a loss)
sed -nE 's/^([0-9]+): .* at ([0-9]+)( health.*)?$/\1 \2/p' "$log" | awk '$2 != q {print $1, $2; q = $2}' > "$out/pairs.txt"
[ -s "$out/pairs.txt" ] || { echo "$log: no places in it"; exit 1; }
shots=$(awk '{print $2}' "$out/pairs.txt" | sort -nu | paste -sd,)
n=0; while read -r s _; do [ ! -f "$sm/f$(printf %05d "$s").png" ] || n=1; done < "$out/pairs.txt"
[ $n = 1 ] || { echo "no picture in $sm at a frame of $log: --shots must be multiples of 60"; exit 1; }
build/siren603_headless --frames $((${shots##*,} + 1)) --shot "$shots" --press "$(cat "$presses")" --out "$out/ours" --save "$out/save" --no-sound --no-bloom --gpu 496x384 "$@" > "$out/ours.log" 2>&1
while read -r s o; do
  a=$sm/f$(printf %05d "$s").png b=$out/ours/f$(printf %05d "$o").png
  if [ -f "$a" ] && [ -f "$b" ]; then echo "$a $b $s $o $out"; fi
done < "$out/pairs.txt" | xargs -P3 -L1 sh -c 'magick \( "$0" -alpha off \) "$1" +append -resize 640x -gravity south -fill white -undercolor black -annotate 0 "SM $2 | ours $3" "$4/p$2.png"'
echo "$(ls "$out"/p*.png | wc -l) pairs in $out"
