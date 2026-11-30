# Shared-witness Full-RNS theorem

**Conditional theorem.** Suppose (i) every coordinate of each `M_i w-c_i`
has a unique centered integer representative inside a certified interval,
(ii) `k_i=(M_i w-c_i)/q_i` lies within a certified extracted norm bound, and
(iii) all equations are imposed on one common integer `w`.  Then acceptance
of all exact equations `M_iw-c_i-q_i k_i=0` in the proof field implies the
original full CRT-RNS BGV relation for that same `w`.

*Proof.* Each equality is an equality of integers by (i), not an equality
only modulo the proof modulus. Reducing produces the BGV component equation
modulo q_i. CRT combines the six coprime primes. The common variable is the
same in every relation by (iii); without (iii) CRT has no witness-binding
meaning. Conversely exact BGV equations define the integral quotients in
(ii). Coefficient segmentation is injective, so no BGV coefficient is lost.
∎

This is an equivalence theorem for a *specified bounded relation*. It is not
yet a LaZer knowledge-soundness theorem: that requires generated parameters
covering all quotient variables and a proof that extraction preserves the
integer/no-wrap premises.
