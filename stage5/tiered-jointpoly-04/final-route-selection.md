# Tiered arithmetic route selection

## Evidence

1. Frozen D5-39 Fixed-Eager and Fixed-Lazy pass the complete 59,049 raw-input
   functional matrix.
2. The two independent exact-integer propagation engines agree for all 109
   D5-39 accounting nodes and both result in a vacuous `Q-6A` certificate.
3. Retaining a non-unit final correction factor can at most remove the last
   public factor-96 charge (6.585 bits), leaving an approximately 129-bit
   terminal deficit.
4. The bounded five-level × two-route schedule search found no non-vacuous
   candidate under unchanged Context, Setup and `W_valid`.
5. The present internal matched benchmark gives Fixed-Lazy a real arithmetic
   speed advantage over Fixed-Eager and Stock-Eager, but it is single-key
   correctness evidence only.

## Decision

`FINAL-ARITHMETIC-ROUTE: PAUSE-TIERED-CERTBGV-AS-MAIN-PROTOCOL`.

The reason is certificate failure, not a functional counterexample and not an
absence of internal speed.  Tiered D5-39 remains an independent arithmetic
research artifact.  It is not eligible for Stage 6 threshold setup or a
malicious-security claim unless a future, fully explicit DAG obtains a
non-vacuous universal bound under an independently checked setup model.
