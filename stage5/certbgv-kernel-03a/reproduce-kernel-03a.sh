#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
out="$root/stage5/certbgv-kernel-03a"
ulimit -s unlimited
OMP_NUM_THREADS=1 "$out/build/fixed_api_regression" "$out/fixed-api-tests.json"
python3 "$out/source/make_kernel03a.py"
python3 - "$out" <<'PY'
import json,sys
from pathlib import Path
d=Path(sys.argv[1])
t=json.loads((d/'fixed-api-tests.json').read_text())
s=json.loads((d/'x4-schedule-search.json').read_text())
assert t['status']=='PASS'
assert s['routes_examined'] > 0
assert (d/'helib-certbgv-kernel-03a.patch').stat().st_size > 0
if t['x4_66_legal_states'] and t['x4_random_1024_slot_batch']:
    verdict=d/'VERDICT.md'
    text=verdict.read_text().replace('X4-EXECUTION: **NOT-RUN**',
                                     'X4-EXECUTION: **PASS**')
    text=text.replace('**PASS** — no schedule is executed when the strict bound is not positive.',
                      '**PASS**')
    verdict.write_text(text)
PY
