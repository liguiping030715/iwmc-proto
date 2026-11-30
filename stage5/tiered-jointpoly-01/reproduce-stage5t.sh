#!/usr/bin/env bash
set -euo pipefail
r="$(cd "$(dirname "$0")" && pwd)"
python3 "$r/exact-degree-verifier.py"
python3 "$r/independent-oracle.py"
python3 "$r/rank-factorization.py"
python3 "$r/influence-analysis.py"
python3 "$r/parameter-sweep.py"
python3 - "$r" <<'PY'
import json,sys
from pathlib import Path
r=Path(sys.argv[1]);x=json.loads((r/"t01-results.json").read_text())
assert (x["top_coefficient"],x["global_slice_22_0"],x["tier_matrix_rank"],x["counterexample_rank"])==(176,88,4,10)
assert x["raw_degree"]==20 and x["global_degree"]==22
z=json.loads((r/"rank-factorization.json").read_text());assert z["exact_factorization_verified"] and z["rank"]==4
for n in ("tiered-degree-theorem.md","representation-separation.md","circuit-dag.json","operation-ledger.csv","parameter-sweep.csv","counterexamples.json","VERDICT.md"):
 assert (r/n).exists(),n
print("tiered T01-T05 verification: PASS")
PY
