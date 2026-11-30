# Stage 5T-03 certificate-recovery verdict

- `NUMERIC-INTEGRITY`: **PASS** — exact terminal values independently match
  the supplied reference: `log2(Q)=107.7849088371`, Eager
  `log2(A)=234.1574472918`, and Lazy `log2(A)=240.7424097925`.
- `INDEPENDENT-PROPAGATION`: **PASS** — a separately implemented,
  integer-only propagator reconstructed 109 node values from the frozen
  Context, setup constants and DAG; all `Q` and `A` values match the primary
  carrier.  It does not import the primary generator.
- `FIXED-SCHEDULE-FEASIBILITY`: **FAIL (bounded search)** — all ten searched
  fixed public depth-offset schedules (five levels × Eager/Lazy) are vacuous
  under the inherited setup and witness bounds.  The existing level-0
  schedules remain the only actually executed ones; no unimplemented
  candidate is represented as an execution result.
- `PHASE-AWARE-CIRCUIT-FEASIBILITY`: **UNVERIFIED** — Gate R5 was not opened:
  this recovery pass is limited to scheduling, not a new D5-39 circuit.
- `FULL-INPUT-AGGREGATION`, `FULL-EAGER-CORRECTNESS`,
  `FULL-LAZY-CORRECTNESS`: **PASS** — the frozen fixed implementations passed
  all 59,049 raw ternary inputs.
- `ACTUAL-OPERATION-LEDGER`: **PASS** — Eager 39 multiplications / 39 actual
  relinearizations; Lazy 39 / 28.
- `TIERED-CERTBGV-UNIVERSAL`: **VACUOUS** — neither route satisfies exact
  `Q - 6A > 0` under the inherited conservative universal bounds.
- `MATCHED-PERFORMANCE`: **NOT-RUN** — no formal persistent-harness samples
  are fabricated from exhaustive-correctness runtimes.

The terminal Lazy bound is about 96 times Eager's, not better: its deferred
three-component output requires a terminal relinearization followed by
`factorAlignFixed(1)`, whose public worst-case centered multiplier is 96.
Runtime correctness remains ordinary single-key BGV evidence only.  This is
not a threshold, flooding, or malicious-security result.
