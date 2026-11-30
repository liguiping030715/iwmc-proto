#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
python3 stage5/final-arithmetic-selection-01/baseline_degree_audit.py
cmake -S stage5/final-arithmetic-selection-01/source -B stage5/final-arithmetic-selection-01/build -DCMAKE_PREFIX_PATH=/home/liguiping/iwmc-certbgv-kernel-helib/install-cert
cmake --build stage5/final-arithmetic-selection-01/build -j2
ulimit -s unlimited
OMP_NUM_THREADS=1 stage5/final-arithmetic-selection-01/build/tiered_msb_bench stage5/final-arithmetic-selection-01/msb-raw.csv
(
  cd stage5/final-arithmetic-selection-01
  OMP_NUM_THREADS=1 ../tiered-jointpoly-04/build/fixed_lazy_bench
)
python3 stage5/final-arithmetic-selection-01/summarize.py
