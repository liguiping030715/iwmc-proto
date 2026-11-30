# H8 dependency audit

## What rank and random projection do prove

For a *fixed, nonzero residual* chosen before `tA1`, an ideal uniformly
expanded projection row rejects with the usual `1/q_i` factor.  This supports
the pre-commit branch of the Fiat--Shamir analysis, subject to the SHAKE/XOF
idealisation and its 256-bit seed limitation.  It does **not** establish that
there is no short residual in the projection kernel.

## Adaptive distinction

After `tA1` is committed, a proof adversary sees the projection seed.  Any
replacement witness has difference `delta` constrained by `A1*delta=0`; if
also `L*(delta)=0`, all projection rows accept automatically.  Proving that
no legal such `delta` exists is an instance-specific short-vector exclusion.
The existing Gaussian-heuristic figures are not a reduction or deterministic
lower bound.  Therefore they cannot turn H8 into deterministic, statistical,
or standard-assumption computational binding.

The historical adaptive game gives a different conditional route: reduce a
nonzero witness switch to `MSIS(21,803,2^28.06)`, while a fixed invalid
witness has ideal-row probability at most `q_H*2^-970.09`.  This route still
requires a formal reduction for the exact XOF construction and does not prove
the witness-uniqueness H8 claim.

## Dependency result

H8 is **not a replacement for** the LaZer knowledge error, FS programming,
or MSIS extraction theorem.  Conversely, a valid exact MSIS reduction could
potentially make H8 unnecessary for semantic binding, but that is not proved
by the frozen H8 material.  The correct current label is `H8_CONDITIONAL /
UNVERIFIED`, not a 1940-bit deterministic binding theorem.
