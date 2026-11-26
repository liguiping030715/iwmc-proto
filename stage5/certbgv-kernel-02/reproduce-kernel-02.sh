#!/usr/bin/env bash
set -euo pipefail
ROOT=$(git rev-parse --show-toplevel)
python3 "$ROOT/stage5/certbgv-kernel-02/make_kernel02.py"
python3 - "$ROOT" <<'PY'
import json,sys
from pathlib import Path
d=Path(sys.argv[1])/'stage5/certbgv-kernel-02'; x=json.loads((d/'universal-aggregation-bounds.json').read_text());assert x['margin_L_bits']>0 and x['margin_V_lazy_bits']>0
PY
