# H8 security proof attempt and stopping point

**Claim attempted.** For every public frozen statement, no nonzero difference
of two legal short witnesses belongs to every full-RNS projection kernel.

**Derivation.** Subtracting two real channel equations gives
`pk_0*dr+t*deprime+E^T(dpos-dneg)=0` and
`pk_1*dr+t*de1=0` modulo each ciphertext prime.  The L2 constraints imply
blockwise bounds on this difference.  Thus H8 would follow from an
instance-specific lower bound on the shortest nonzero vector of this
structured q-ary/ideal lattice inside the additional ternary constraints.

**Stopping point.** The available Gaussian-heuristic estimates describe an
expected minimum, not a proven lower bound.  They cannot be upgraded to a
standard SIS/MSIS reduction merely by running a lattice estimator.  The
frozen documents do not provide a reduction from a hypothetical legal H8
violation to a standard SIS/MSIS challenger; the public `pk` and the coupled
RNS equations must be embedded correctly for such a reduction.

**Result.** No deterministic proof, standard-assumption reduction, or real
counterexample is obtained.  The toy result only proves why rank/nullity or
finite tests cannot establish H8.  A safe protocol repair has not been
selected; therefore there is no complete Gate-1 soundness repair.
