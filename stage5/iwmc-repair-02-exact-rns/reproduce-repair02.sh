#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
python3 stage5/iwmc-repair-02-exact-rns/audit_exact_rns.py
python3 -c "import json; x=json.load(open('stage5/iwmc-repair-02-exact-rns/real-proof-tests.json')); assert x['layout_audit']['quotient_coefficients']==196608; print('exact-RNS layout audit reproduced')"
