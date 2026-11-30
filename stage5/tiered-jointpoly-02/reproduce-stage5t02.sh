#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
cmake -S stage5/tiered-jointpoly-02/source -B stage5/tiered-jointpoly-02/build \
  -DCMAKE_PREFIX_PATH=/home/liguiping/iwmc-certbgv-kernel-helib/install-cert
cmake --build stage5/tiered-jointpoly-02/build -j2
python3 stage5/tiered-jointpoly-02/independent-dag-verifier.py
(
  cd stage5/tiered-jointpoly-02
  ulimit -s unlimited
  OMP_NUM_THREADS=1 ../tiered-jointpoly-02/build/tiered_stock
  OMP_NUM_THREADS=1 /usr/bin/time -v ../tiered-jointpoly-02/build/tiered_raw >raw-run.log 2>&1
  # The unscheduled fixed-top control is required to fail.  Preserve the log
  # and assert that it does not get silently upgraded to a successful route.
  set +e
  OMP_NUM_THREADS=1 /usr/bin/time -v ../tiered-jointpoly-02/build/tiered_fixed >fixed-run.log 2>&1
  fixed_rc=$?
  set -e
  test "$fixed_rc" -ne 0
)
python3 stage5/tiered-jointpoly-02/collect_results.py
