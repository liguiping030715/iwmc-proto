#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$root/../.." && pwd)"
cd "$repo"
python3 "$root/exact-feasibility.py"
python3 - "$root" <<'PY'
import hashlib,json,sys
from pathlib import Path
r=Path(sys.argv[1]); m=json.loads((r/"freeze-manifest.json").read_text())
for rel,digest in m["file_sha256"].items():
 actual=hashlib.sha256((r.parents[1]/rel).read_bytes()).hexdigest()
 assert actual==digest,(rel,actual,digest)
x=json.loads((r/"feasibility-results.json").read_text())
assert int(x["Q_out"])>6*int(x["A_out"])
assert int(x["B_extra"])==(int(x["Q_out"])-6*int(x["A_out"]))//6
assert all(v["nonempty"] for v in x["parameter_rows"])
for name in ("ideal-functionality.md","adversary-model.md","published-threshold-methods.md","candidate-protocols.md","threshold-correctness-theorem.md","privacy-bound-analysis.md","security-obligations.md","VERDICT.md"):
 assert (r/name).exists(),name
print("stage6a feasibility verification: PASS")
PY
