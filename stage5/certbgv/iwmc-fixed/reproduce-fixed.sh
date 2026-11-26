#!/usr/bin/env bash
set -euo pipefail
ROOT=/home/liguiping/iwmc-stage5-fixed
export OMP_NUM_THREADS=1
cmake --build "$ROOT/encoding-build" -j1
"$ROOT/encoding-build/fixed_encoding_probe" "$ROOT/encoding-equivalence.json"
python3 "$ROOT/make_fixed.py"
python3 - "$ROOT" <<'PY'
import hashlib,json,sys
from pathlib import Path
r=Path(sys.argv[1]); m=json.loads((r/'freeze-manifest.json').read_text())
for x in m['files']:
 p=Path(x['path'])
 if 'sha256' in x: assert p.is_file() and hashlib.sha256(p.read_bytes()).hexdigest()==x['sha256'],p
assert json.loads((r/'encoding-equivalence.json').read_text())['round_trip_pass']==70
assert 'UNVERIFIED' in (r/'VERDICT.md').read_text()
PY
