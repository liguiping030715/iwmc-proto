# Exact-RNS relation for B-single

Let the original *shared integer* core be
`w=(r,eprime,e1,pos,neg) in Z^(3n+2s)`, with `n=16384`, `s=1024`, hence
51200 coefficient coordinates.  For each ciphertext RNS prime `q_i` and
each channel `ch`, define the public integer linear matrix `M_(i,ch)` from
the real BGV multiplication/encoding map.  The exact relation is not merely
`M w = c (mod q_i)`: it introduces a shared-witness quotient vector
`k_(i,ch)` and proves coefficientwise

```
M_(i,ch) w - c_(i,ch) = q_i k_(i,ch)                 (E_i,ch)
```

for all six primes and both channels.  `r,eprime,e1,pos,neg` occur once and
are reused in every equation.  Booleanity/mutual exclusion of `pos,neg`, the
three exact L2 blocks, 54 slack zero selectors, canonical statement/session
digest, and the existing quotient-recombination constraints remain separate
constraints on that same witness.

For fixed integer representatives, CRT says all six `(E_i,ch)` hold iff the
same residual is zero modulo the product Q.  Conversely a complete-Q BGV
relation yields these equations by defining the *unique* integer quotients.
This equivalence fails if the `w` copies differ by prime; sharing `w` is
therefore mandatory, and per-prime short witnesses are explicitly rejected.

The LaZer degree-64 ring is not claimed to be a BGV-ring homomorphism.  The
sound route is coefficient segmentation: map every BGV coefficient vector to
256 degree-64 LaZer polynomials, and encode each public BGV multiplication as
its integer coefficient matrix.  This is injective as a Z-linear encoding;
the ring multiplication is represented by `M`, not by a ring conversion.

The remaining required proof obligation is a no-wrap bound in the LaZer
modulus `q_zk=2^96+765`, including all quotient and matrix-product
coordinates.  A coarse frozen bound gives `|M w| < 2^82` for the pk*r term
(`||pk||_2 < 2^66`, `||r||_2 <= 2^15`), leaving only a coarse 13-bit gap to
`q_zk/2`; the exact `E` and centered-RNS bounds still require machine
certification before this becomes a theorem.
