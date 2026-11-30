# Final arithmetic-route selection — interim evidence

The functionality is frozen as `[(H+N) >= 11] AND [(H-3N) >= 0]` for ten
ternary labels with weights `(5,5,5,1,1,1,1,1,1,1)`.  The independent finite
field audit establishes 270 reachable weighted states, a degree-22 global
joint interpolant, and separate polynomial degrees 22 (coverage) and 85
(agreement).  The latter agreement degree remains 85 even after conditioning
on coverage success.

Two routes have been remeasured in this directory under one-thread execution:

| route | plaintext ring | status | median complete server time |
|---|---:|---|---:|
| original IWMC-MSB | `p=2,r=8` | measured correct, ten trials | see `performance-summary.json` |
| Tiered-D5-39 Fixed-Lazy | `p=193,r=1` | measured correct, ten trials; universal certificate remains VACUOUS | see `performance-summary.json` |

This is **not yet a final route selection**.  The Global-Weighted-JointPoly
and Range-Optimized-Separate routes have their exact degree certificates but
do not yet have their required real-HElib implementations, full correctness
matrices, or matched ten-trial measurements.  Selecting a winner now would be
an unsupported comparison.  In particular, the Tiered-D5-39 timing cannot be
promoted to a malicious-safe route because its frozen universal certificate is
vacuous.
