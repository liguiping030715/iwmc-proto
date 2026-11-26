# Kernel-03 verdict

- FIXED-API: **FAIL** (only tensorFixed exists)
- D5-DAG-INTEGRITY: **PASS**
- FIXED-Q-BUDGET: **VACUOUS** — first failure `x4`
- FIXED-LEVEL-BUDGET: **UNVERIFIED**
- FIXED-SCHEDULE-CONFORMANCE: **FAIL**
- FULL-D5-CORRECTNESS: **UNVERIFIED**
- FULL-D5-UNIVERSAL: **UNVERIFIED**
- FULL-D5-PERFORMANCE: **UNVERIFIED**
- FREEZE-INTEGRITY: **PASS**

The Fixed-Q sufficient bound first fails at `x4`. This is a conservative-bound failure, not an implementation counterexample. No complete fixed schedule was emitted or executed.
