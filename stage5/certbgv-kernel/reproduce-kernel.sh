#!/usr/bin/env bash
set -euo pipefail
ROOT=$(git rev-parse --show-toplevel)
K="$ROOT/stage5/certbgv-kernel"
test -n "${CERTBGV_HELIB_PREFIX:-}" || { echo 'set CERTBGV_HELIB_PREFIX to the isolated HElib install prefix' >&2; exit 2; }
cmake -S "$K/source" -B "$K/build" -DCMAKE_PREFIX_PATH="$CERTBGV_HELIB_PREFIX"
cmake --build "$K/build" -j1
ulimit -s unlimited; OMP_NUM_THREADS=1 "$K/build/certbgv_kernel" "$K/aggregation-correctness.json"
python3 "$K/make_kernel.py"
python3 - "$K" <<'PY'
import json,sys
from pathlib import Path
k=Path(sys.argv[1]); assert json.loads((k/'aggregation-correctness.json').read_text())['status']=='PASS'; assert 'UNVERIFIED' in (k/'VERDICT.md').read_text()
PY
