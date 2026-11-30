#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
python3 "$root/canonical-degree-verifier.py"
python3 "$root/generalized-circuit-construction.py"
python3 - "$root" <<'PY'
import csv,json,sys
from pathlib import Path
r=Path(sys.argv[1])
d=json.loads((r/"d5-optimality-certificate.json").read_text())
g=json.loads((r/"generalized-construction-report.json").read_text())
assert d["top_coefficient"]==142 and d["raw_inputs"]==59049
assert d["minimum_raw_degree"]==20 and d["raw_depth_lower_bound"]==5
assert g["frozen_newton_nonzero_terms"]==27 and g["all_66_states_verified"]
assert g["zero_top_case"]["exact_degree"]==127
rows=list(csv.DictReader((r/"parameter-sweep.csv").open()))
q=[x for x in rows if x["K"]=="64" and x["c"]=="1" and x["a"]=="1" and x["b"]=="2" and x["p"]=="257"]
assert len(q)==1 and q[0]["raw_degree"]=="127"
for n in ("raw-input-degree-theorem.md","generalized-degree-theorem.md","generalized-circuit-construction.md","circuit-complexity-comparison.csv","published-method-theoretical-comparison.md","weighted-extension-analysis.md","VERDICT.md"):
 assert (r/n).exists(),n
print("generalized-depth verification: PASS")
PY
