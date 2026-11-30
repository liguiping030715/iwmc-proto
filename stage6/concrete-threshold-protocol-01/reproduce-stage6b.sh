#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$root/../.." && pwd)"
cd "$repo"
python3 - "$root" <<'PY'
import json,math,subprocess,sys
from pathlib import Path
r=Path(sys.argv[1])
old=json.loads((r.parents[0]/"threshold-feasibility-01"/"feasibility-results.json").read_text())
new=json.loads((r/"updated-numeric-feasibility.json").read_text())
q,a,b=map(int,(old["Q_out"],old["A_out"],old["B_extra"]))
assert b==(q-6*a)//6 and q>6*a
upper=b//10
cap=(2*upper+1)//(1<<80)
assert int(new["per_share_additive_budget_same_unit"])==upper
assert int(new["lambda80_single_session_max_delta_l1_same_unit"])==cap
assert abs(new["log2_lambda80_single_session_max_delta_l1_same_unit"]-math.log2(cap))<1e-12
for commit in ("6c6a15e2349b29c10a750625a800e3b3657cd064","9e159b75e9c3e80ec2750096cbc503e7d19bc734","4faba8b6e5ecbe5a875185aae3a85cf07f44e3cf"):
 subprocess.run(["git","rev-parse","--verify",commit],check=True,stdout=subprocess.DEVNULL)
for n in ("stage6a-numeric-audit.md","frozen-weighted-multilabel-functionality.md","concrete-protocol-comparison.md","distributed-setup-interface.md","collective-evaluation-key-relation.md","real-ideal-decryption-proof.md","output-authorization.md","selected-threshold-protocol.md","remaining-security-obligations.md","VERDICT.md"):
 assert (r/n).exists(),n
print("stage6b protocol-selection verification: PASS")
PY
