# Stage 5T-02 interim verdict

## Established

* `DAG-39-INTEGRITY: PASS` — the attached DAG hash is independently checked and its 29 decision multiplications / depth 4 and 39 full multiplications / depth 5 are reproduced over all 360 tier states and all 59,049 raw ternary inputs.
* `HE-CORRECTNESS (stock, single-key): PASS` — real HElib evaluation passes both the packed 360-state run and the full encrypted raw-input enumeration.

## Not established

* `LAZY-RELIN-COMPATIBILITY: NOT RUN`.
* `CERTBGV-UNIVERSAL: NOT ESTABLISHED`.

The deliberately fixed-top prototype fails with `Decrypting with too much noise`. This is a concrete negative result for that schedule, not evidence that no fixed-level schedule exists. Its native per-node trace is retained for a separately auditable fixed-level schedule construction.

This record does not claim threshold or malicious security.
