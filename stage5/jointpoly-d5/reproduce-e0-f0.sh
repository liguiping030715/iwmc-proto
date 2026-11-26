#!/usr/bin/env bash
set -euo pipefail
ROOT=/home/liguiping/iwmc-stage5-fhe01-r1
cmake -S "$ROOT/e0/source" -B "$ROOT/e0/build" -DCMAKE_PREFIX_PATH=/home/liguiping/.local/iwmc-helib-2.3 -DCMAKE_CXX_FLAGS=-I"$ROOT/e0/local_include"
cmake --build "$ROOT/e0/build" -j1
python3 "$ROOT/degree_rank.py"
OMP_NUM_THREADS=1 "$ROOT/e0/build/e0_context_probe" > "$ROOT/e0/context.log"
OMP_NUM_THREADS=1 "$ROOT/e0/build/e0_jointpoly" "$ROOT/actual-operation-ledger.csv" > "$ROOT/e0/eval.log"
python3 "$ROOT/finalize_e0_f0.py"
python3 - <<'PY'
import json
from pathlib import Path
p=Path('/home/liguiping/iwmc-stage5-fhe01-r1')
assert json.loads((p/'actual-context.json').read_text())['simd_slots']==1024
r=json.loads((p/'real-he-correctness.json').read_text())
assert r['direct_encrypted_statistics']['all_slots_correct']
assert r['full_10party_tristate_inputs']['all_slots_correct']
assert json.loads((p/'actual-evaluation-dag.json').read_text())['joint']['ctct_total']==20
assert json.loads((p/'reverse-fresh-noise-budget.json').read_text())['status']=='PARAMETRIC-ONLY'
PY
