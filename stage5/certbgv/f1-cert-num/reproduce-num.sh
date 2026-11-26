#!/usr/bin/env bash
set -euo pipefail
ROOT=/home/liguiping/iwmc-stage5-fhe01-r1-cert-num
export OMP_NUM_THREADS=1
ulimit -s unlimited
cmake --build "$ROOT/build" -j1
: > "$ROOT/setup-raw-traces.log"
"$ROOT/build/num_min" > "$ROOT/num-min.stdout.log" 2> "$ROOT/num-min.stderr.log"
python3 "$ROOT/make_num.py"
python3 - "$ROOT" <<'PY'
import json,sys
from pathlib import Path
r=Path(sys.argv[1]); s=json.loads((r/'setup-certification-results.json').read_text())
assert s['status']=='CERTIFIED-CONDITIONAL' and len(s['records'])==5 and all(x['accepted'] for x in s['records'])
assert json.loads((r/'evaluation-key-usage.json').read_text())['generated']['evaluation_key_RLWE_errors']==3
assert 'UNVERIFIED' in (r/'VERDICT.md').read_text()
PY
