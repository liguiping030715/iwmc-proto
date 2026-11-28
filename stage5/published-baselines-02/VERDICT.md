# Published-Baselines-02 interim verdict

- IZ21-NATIVE: **REPARAMETERIZED**. The p=7 example needs q=120 instead of
  the documented q=90, and m=300 reports zero security; it is functional only.
- IZ21-ADAPTED: **UNVERIFIED**. Native U runs at p=193/m=21845, but its
  predicate has not yet been mapped to q. Native B rejects p>31.
- MMN23-ADAPTED: **UNVERIFIED**.
- MMNFN24-ADAPTED: **UNVERIFIED**.
- RANGE-OPTIMIZED-SEPARATE: **PASS** at plaintext level on all 66 states.
- D5-DEPTH-ADVANTAGE: **POSITIVE** against this Separate form: P_agr has
  degree 37 and hence univariate multiplication-depth lower bound 6, while D5
  has implemented depth 5.
- D5-MULTIPLICATION-ADVANTAGE: **UNVERIFIED**. No optimized Separate
  arithmetic schedule has been executed yet.
- D5-PERFORMANCE-ADVANTAGE: **UNVERIFIED**.
- PUBLISHED-BASELINE-FAIRNESS: **LIMITED**.
- FREEZE-INTEGRITY: **PASS**.

This is an interim fail-closed result. It is not an HE performance comparison,
not a malicious-security claim, and does not modify CertBGV.
