#!/usr/bin/env bash
set -euo pipefail
R=$(git rev-parse --show-toplevel); python3 "$R/stage5/certbgv-kernel-03/make_kernel03.py"
python3 - "$R" <<'PY'
import csv,sys
from pathlib import Path
r=Path(sys.argv[1])/'stage5/certbgv-kernel-03';x=list(csv.DictReader((r/'per-node-universal-bounds.csv').open()));assert next(a for a in x if not eval(a['fixed_q_margin_positive']))['node']=='x4'
PY
