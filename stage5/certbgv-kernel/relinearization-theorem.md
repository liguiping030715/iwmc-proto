# Explicit relinearization status

The overlay delegates the one explicit final relinearization to frozen HElib's `Ctxt::reLinearize`: special-prime mod-up, three-digit decomposition, key-switch matrix multiplication, and special-prime mod-down. The setup contains one three-column `s^2 -> s` matrix under the F_Setup-hybrid bounds `B_sk=2^12`, `B_error=2^20`.

A numeric universal `B_ks+B_round` is **not signed**: the prior certificate records digit support but not a complete certified fresh-client bound nor an exact all-input rounding recurrence. Consequently the correct status is PROVED-CONDITIONAL for the algebraic relinearization relation and UNVERIFIED for a concrete universal numeric bound.
