# CertBGV kernel verdict

- REPOSITORY-INTEGRATION: **PASS**
- FIXED-TENSOR: **PROVED-CONDITIONAL**
- FIXED-SQUARE: **PROVED-CONDITIONAL**
- RAW-AGGREGATION: **PROVED-CONDITIONAL**
- EXPLICIT-RELINEARIZATION: **PROVED-CONDITIONAL** (algebraic path only)
- NUMERIC-BOUNDS: **UNVERIFIED**
- LAZY-AGGREGATION-VALUE: **POSITIVE** (10 to 1 effective relinearizations; no noise-order claim)
- FREEZE-INTEGRITY: **PASS**

The fixed-modulus kernel is functionally established under F_Setup-hybrid and explicit metadata preconditions. A concrete universal relinearization/noise bound is not yet established, so the work does not enter flooding, Gate 1 migration, Hybrid, or a full safety claim.
