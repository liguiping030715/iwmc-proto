#!/usr/bin/env bash
set -euo pipefail
ROOT=/home/liguiping/iwmc-stage5-fhe01-r1-f1
cmake -S "$ROOT/source" -B "$ROOT/build" -DCMAKE_PREFIX_PATH=/home/liguiping/.local/iwmc-helib-2.3 -DCMAKE_CXX_FLAGS=-I"$ROOT/local_include"
cmake --build "$ROOT/build" -j1
OMP_NUM_THREADS=1 "$ROOT/build/f1_probe" > "$ROOT/f1-probe.log"
python3 "$ROOT/make_f1.py"
python3 - <<'PY'
import json
from pathlib import Path
p=Path('/home/liguiping/iwmc-stage5-fhe01-r1-f1')
assert json.loads((p/'setup-good-event.json').read_text())['union_objects']['key_switch_errors']==105
assert len(json.loads((p/'actual-parameter-recovery.json').read_text())['primes'])==14
assert json.loads((p/'ring-norm-certificate.json').read_text())['log2_certified_C_inv']>300000
assert json.loads((p/'ordinary-correctness-feasibility.json').read_text())['status']=='UNVERIFIED'
PY
