#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
cmake -S stage5/tiered-jointpoly-03/source -B stage5/tiered-jointpoly-03/build -DCMAKE_PREFIX_PATH=/home/liguiping/iwmc-certbgv-kernel-helib/install-cert
cmake --build stage5/tiered-jointpoly-03/build -j2
python3 stage5/tiered-jointpoly-03/build_universal_certificate.py
python3 stage5/tiered-jointpoly-03/independent-certificate-verifier.py
python3 stage5/tiered-jointpoly-03/independent_phase_propagator.py
python3 stage5/tiered-jointpoly-03/search_fixed_levels.py
(
 cd stage5/tiered-jointpoly-03; ulimit -s unlimited
 OMP_NUM_THREADS=1 build/full_fixed_eager
 OMP_NUM_THREADS=1 build/full_fixed_lazy
)
