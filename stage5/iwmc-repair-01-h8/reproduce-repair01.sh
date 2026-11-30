#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
python3 stage5/iwmc-repair-01-h8/counterexample-search.py
python3 - <<'PY'
import json
p='stage5/iwmc-repair-01-h8/counterexample-results.json'
x=json.load(open(p))
assert x['hits'] and x['interpretation'].startswith('TOY_')
print('toy projection-kernel search reproduced; no protocol verdict is inferred')
PY
