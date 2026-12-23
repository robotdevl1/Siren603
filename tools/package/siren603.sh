#!/bin/sh
# Starts Emergency Call Ambulance from this folder (the data made from your
# ROMs in data/, saves and settings in save/, the recompiler's cache in
# cache/). Steam: Add a Non-Steam Game > Browse > this file. Options go to
# siren603 (./siren603 --help), e.g. ./siren603.sh --size 1280x720
cd "$(dirname "$0")" || exit 1
mkdir -p save roms
exec ./siren603 "$@"
