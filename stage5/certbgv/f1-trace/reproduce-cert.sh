#!/usr/bin/env bash
set -euo pipefail
ROOT=/home/liguiping/iwmc-stage5-fhe01-r1-f1-cert
cmake -S "$ROOT/source" -B "$ROOT/build" -DCMAKE_PREFIX_PATH=/home/liguiping/.local/iwmc-helib-2.3
cmake --build "$ROOT/build" -j1
/usr/bin/time -v env OMP_NUM_THREADS=1 "$ROOT/build/exact_trace" > "$ROOT/trace.log" 2> "$ROOT/trace-resource.log"
python3 "$ROOT/exact-trace-certificate.py"
python3 "$ROOT/make_cert.py"
python3 - <<'PY'
import json
from pathlib import Path
p=Path('/home/liguiping/iwmc-stage5-fhe01-r1-f1-cert')
d=json.loads((p/'trace-certificate-tests.json').read_text());assert len(d['rows'])==35 and all(x['accepts'] for x in d['rows'])
assert json.loads((p/'norm-constant-replacement.json').read_text())['safe_rational_D']==3
assert json.loads((p/'ordinary-correctness-feasibility.json').read_text())['ORDINARY-CORRECTNESS']=='UNVERIFIED'
PY
