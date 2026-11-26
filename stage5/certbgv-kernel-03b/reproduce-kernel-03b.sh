#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cmake --build "$root/stage5/certbgv-kernel-03b/build" -j2
ulimit -s unlimited
OMP_NUM_THREADS=1 "$root/stage5/certbgv-kernel-03b/build/fixed_d5" "$root/stage5/certbgv-kernel-03b/full-d5-correctness.json"
python3 "$root/stage5/certbgv-kernel-03b/joint-schedule-search.py"
python3 - "$root/stage5/certbgv-kernel-03b" <<'PY'
import csv,json,sys
from pathlib import Path
d=Path(sys.argv[1]); s=json.loads((d/'schedule-search-results.json').read_text())
assert s['coverage']['linear_factor_targets']==192
assert len(list(csv.DictReader((d/'per-node-universal-bounds.csv').open())))>20
PY
