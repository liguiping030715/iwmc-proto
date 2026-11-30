# Stage 5T-03 verdict — partial closure

- `FULL-INPUT-AGGREGATION`: **PASS** — Eager and Lazy each pass all 59,049 raw ternary inputs.
- `FULL-EAGER-CORRECTNESS`: **PASS**.
- `FULL-LAZY-CORRECTNESS`: **PASS**.
- `ACTUAL-OPERATION-LEDGER`: **PASS** — 39/39 Eager and 39/28 Lazy.
- `EAGER-UNIVERSAL`, `LAZY-UNIVERSAL`: **VACUOUS** under the inherited conservative fresh/setup bounds; both fail an exact integer `6A<Q` check.
- `INDEPENDENT-CERTIFICATE-AUDIT`: **PARTIAL** — an exact integer checker confirms the emitted carriers are vacuous, but a fully separate propagation implementation remains outstanding.
- `MATCHED-PERFORMANCE`: **NOT-RUN**.
- `THRESHOLD-ARITHMETIC-INTERFACE`: **INCOMPLETE**.

The experimental correctness is ordinary single-key BGV only; it is neither a
threshold nor malicious-security proof.
