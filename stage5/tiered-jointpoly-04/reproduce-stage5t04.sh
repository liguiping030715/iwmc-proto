#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
python3 stage5/tiered-jointpoly-04/phase_aware_screen.py
python3 stage5/tiered-jointpoly-03/independent_phase_propagator.py
python3 stage5/tiered-jointpoly-03/independent-certificate-verifier.py
cmake -S stage5/tiered-jointpoly-04/source -B stage5/tiered-jointpoly-04/build -DCMAKE_PREFIX_PATH=/home/liguiping/iwmc-certbgv-kernel-helib/install-cert
cmake --build stage5/tiered-jointpoly-04/build -j2
(
 cd stage5/tiered-jointpoly-04; ulimit -s unlimited
 OMP_NUM_THREADS=1 build/stock_eager_bench stock-eager-raw.csv
 OMP_NUM_THREADS=1 build/fixed_eager_bench fixed-eager-raw.csv
 OMP_NUM_THREADS=1 build/fixed_lazy_bench fixed-lazy-raw.csv
)
python3 stage5/tiered-jointpoly-04/summarize_fixed_benchmark.py
