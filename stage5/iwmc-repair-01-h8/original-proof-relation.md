# Restored frozen relation

This audit uses the frozen B-single map, not an abstract `Aw=b` replacement.
For `n=16384`, six RNS ciphertext primes, `t=256`, and 1024 slots, its core
is `(r,eprime,e1,positive,negative)` of coefficient dimension
`3n+2*1024=51200`.  For each XOF-expanded alpha row, the two real dual
relations are:

```
L*_0 = pk_0*r + t*eprime + E^T(positive-negative),
L*_1 = pk_1*r + t*e1.
```

The verifier checks `alpha · L*_ch = alpha · ct_ch (mod q_i)`, with 3
repetitions for each of 6 primes and both channels.  `alpha` is derived after
the first LaZer commitment: `cseed=H(tA1 || stmt)`, then SHAKE domain
`IWMC-PROJECTION-ALPHA-v1` expands `(channel,prime,repetition)`.  The core
blocks have exact L2 constraints; ternary labels are encoded by the
positive/negative blocks.  The 54 zero selectors constrain three *slack*
polynomials, not these 51200 core coordinates.

Sources (read-only): `iwmc-stage4-p14/exact-projection-map.md` sections
0--2; `adaptive-binding-game.md` sections 1--3; and
`iwmc-stage4-p18-gate1/lemma-h8-kernel-closure.md`.

H8 is the extra statement that no nonzero legal witness difference lies in
the intersection of all `ker(L*_p)`.  It is not established by the projection
rank: a single channel map has rank 16384 and a 34816-dimensional kernel.
