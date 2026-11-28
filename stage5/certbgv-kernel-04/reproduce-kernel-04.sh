#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
python3 "$root/stage5/certbgv-kernel-04/verify_kernel04.py"
python3 - "$root/stage5/certbgv-kernel-04" <<'PY'
import json,sys
from pathlib import Path
d=Path(sys.argv[1]); a=json.loads((d/'independent-numeric-certificate.json').read_text()); n=json.loads((d/'certificate-negative-tests.json').read_text())
assert a['status']=='PASS' and int(a['B_extra_floor'])>0 and n['status']=='PASS'
PY
