# IWMC Repair-02 — Exact RNS Input Proof

| gate | verdict |
|---|---|
| EXACT-RELATION-EQUIVALENCE | PROVED-CONDITIONAL |
| SHARED-WITNESS-BINDING | PROVED-CONDITIONAL at integer-relation level |
| RING-CONVERSION-SOUNDNESS | PROVED-CONDITIONAL for coefficient segmentation; no-wrap UNVERIFIED |
| PROOF-KNOWLEDGE-SOUNDNESS | UNVERIFIED |
| H8-INDEPENDENCE | CONDITIONAL design only |
| GROUP-B-REAL-PROOF | NOT-RUN |
| FRESH-CIPHERTEXT-BOUND | UNCHANGED; not repair-certified |
| E2-PERFORMANCE | UNVERIFIED |
| REPAIR-FEASIBILITY | BLOCKED_ON_PARAMETER_REGENERATION_AND_KNOWLEDGE_PROOF |

B-single needs 196608 quotient coefficients (3072 degree-64 polynomials)
in addition to its 51200 shared-core coefficients. The frozen 800-polynomial
LaZer parameter set and extraction theorem do not cover that layout.
