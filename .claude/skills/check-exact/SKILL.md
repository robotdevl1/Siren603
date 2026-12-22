---
name: check-exact
description: Check the board is still exact after a change to the CPU, the recompiler, the board's timing or a device's reads (recompiler against interpreter). Prints only whether runs match and the first difference.
---
# Exactness checks (core TECHNICAL 7, 8)

Report only pass or the first divergence.

1. Block by block: `M3_JIT_CHECK=1 M3_NO_JIT_CACHE=1 build/siren603_headless --frames 600 ... | tail -5`
2. Whole runs: `core/tools/dev/jit_exact.sh 3000` (needs `EEPROM_eca` and
   `RACE` / `JIT_RACE` in `core603.conf`: not known yet).
3. A core change also: Cab603's own skill of this name and its `regress.sh`.
