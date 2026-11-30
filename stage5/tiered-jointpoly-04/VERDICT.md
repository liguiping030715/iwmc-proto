# Stage 5T-04 verdict

- `PHASE-AWARE-CIRCUIT-FEASIBILITY`: **LIMITED / NO CERTIFIED CANDIDATE**.
  The D5-39 terminal-factor audit and 256 exact-function basis transforms do
  not produce a new explicit fixed-API DAG with a non-vacuous bound.
- `CERTIFICATE-RECOVERY`: **FAIL**.  Eager and Lazy remain vacuous under the
  independently matched exact-integer propagation model.
- `INTERNAL-MATCHED-PERFORMANCE`: **PASS (correctness-tested only)**.  Ten
  paired trials on the shared raw batch yielded medians: Stock-Eager 6452.010
  ms, Fixed-Eager 5551.255 ms, Fixed-Lazy 4898.620 ms.  Stock-Lazy is not a
  distinct public-API route because stock `Ctxt::multiplyBy` relinearizes.
- `IWMC-MSB-ADVANTAGE`: **UNVERIFIED**.
- `GLOBAL-WEIGHTED-ADVANTAGE`: **UNVERIFIED**.
- `FINAL-ARITHMETIC-ROUTE`: **PAUSE-TIERED-CERTBGV-AS-MAIN-PROTOCOL**.

No timing result is interpreted as a threshold, flooding, malicious-security,
or universal-correctness result.  The full input correctness data are retained
as ordinary single-key BGV experiments.
