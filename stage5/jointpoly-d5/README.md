# JointPoly-D5 — Stage 5 research snapshot

Source snapshot: `iwmc-stage5-fhe01-r1`, captured 2026-11-26.
Branch: `research/jointpoly-d5`.

## Status

**FUNCTIONAL-PASS / SECURITY-BLOCKED.** This is a research snapshot, not a
production result and not a security proof. The original verdict files are
preserved in this directory; do not upgrade their status.

## What this snapshot establishes

- **HE-CONTEXT: PASS** — `m=21845`, `phi(m)=16384`, `p=193`, `r=1`, 1024 SIMD slots.
- **HE-CORRECTNESS: PASS** — all 66 legal states pass both direct encrypted
  statistics and complete ten-party trinary paths.
- **ACTUAL-DAG: PASS** — observed 20 joint products at depth 4 and 30 total
  products at depth 5, with explicit relinearization.
- **Gate C algebra: PASS** for the D5 candidate.
- **Gate D:** equal-weight non-generalization documented.

## What remains open

- **Gate E: NOT RUN**; **Gate F: UNVERIFIED**.
- **STRICT-NOISE: PARAMETRIC-ONLY** — diagnostics were not upgraded to a
  worst-case theorem.
- **ORDINARY-DECRYPTION: UNVERIFIED**; **FLOODING: UNVERIFIED**.
- The blocking requirement is a real `p=193` HElib operation ledger and a
  non-vacuous `p=193` noise theorem.

## Contents

- `VERDICT.md`, `VERDICT-E0-F0.md`
- context / DAG / algebra / noise evidence (JSON, CSV, MD)
- JointPoly-D5 and joint-simplex audit scripts
- `e0/source/` context probe and its raw logs

## Exclusions

Build directories, compiled binaries, object files, static/shared libraries and
summary build logs were excluded. No secret keys or private witness/ciphertext
files are included. Some reproduction scripts retain the original absolute paths
from the research machine; adjust them for a local checkout rather than treating
them as portable build instructions.
