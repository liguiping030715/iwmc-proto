# Matched IWMC-MSB comparison status

This gate is **UNVERIFIED**, not negative or positive.  The frozen original
IWMC-MSB implementation uses a different plaintext ring and was not adapted
to the 10-institution, 5:1 tiered-weight, 50% coverage and 75% consensus
function in this bounded recovery pass.  Its equal-weight or different-ring
results cannot be used as evidence for the tiered route.

The only matched measurements currently available are the three single-key
BGV routes in `raw-performance.csv`: Stock-Eager, Fixed-Eager and Fixed-Lazy.
There is no stock-only lazy route in the public `Ctxt::multiplyBy` API:
that API relinearizes as part of multiplication.  Emulating lazy tensor
accumulation therefore enters the fixed/overlay arithmetic path and must not
be labelled Stock-Lazy.

Global-Weighted-JointPoly and Range-Optimized Separate likewise remain
unimplemented for this exact weighted function and Context; no performance
comparison is asserted for them.
