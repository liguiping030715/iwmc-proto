# IWMC Repair-01 — H8 verdict

| item | verdict |
|---|---|
| ORIGINAL-RELATION-INTEGRITY | PROVED-CONDITIONAL (restored from frozen source evidence) |
| H8-DETERMINISTIC-BINDING | UNVERIFIED |
| H8-STANDARD-ASSUMPTION-REDUCTION | UNVERIFIED |
| H8-ADAPTIVE-SOUNDNESS | UNVERIFIED for H8; separate historical MSIS/ROM game is conditional |
| H8-COUNTEREXAMPLE | TOY-PROJECTION-KERNEL FOUND; no frozen-protocol counterexample |
| REPAIRED-GATE1-SOUNDNESS | UNVERIFIED |
| FRESH-CIPHERTEXT-BOUND-COMPATIBILITY | UNCHANGED / not re-established after any repair |
| E2-COMPRESSION-ADVANTAGE | UNVERIFIED; no secure repaired relation exists to benchmark |

**Final: `H8-REPAIR-01 · BLOCKED`.** The true H8 obligation is a structured,
bounded short-vector exclusion.  The current material supplies heuristic
evidence only.  No finite projection test, lattice-estimator bit count, or
toy search has been promoted to a Gate-1 theorem.
