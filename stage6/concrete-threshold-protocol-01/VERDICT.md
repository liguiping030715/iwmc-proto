# Stage 6B verdict

- STAGE6A-NUMERIC-INTEGRITY: CORRECTED. The lambda=80 same-unit capacity is
  approximately 2^76.746, not 2^106.7; canonical/p scaling was never proved.
- DISTRIBUTED-SETUP-COMPATIBILITY: CONDITIONAL INTERFACE ONLY.
- CONCRETE-PRIVACY-PROOF: UNVERIFIED.
- DECRYPTION-CORRECTNESS: CONDITIONAL on the selected protocol equations and
  new DKG bounds.
- OUTPUT-AUTHORIZATION: SPECIFIED, NOT IMPLEMENTED.
- MALICIOUS-SECURITY-READINESS: DESIGN TARGET ONLY.
- PURE-FHE-READINESS: BLOCKED.

Selected next route is the BGV construction of ePrint 2025/712. No threshold
implementation, privacy claim, or reuse of frozen one-key material is asserted.
