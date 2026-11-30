# Phase-aware circuit analysis

## Terminal factor interface

The frozen Lazy carrier has `A=2955878482060347029415788294790253761106797419104826412588789925051271712`.  Its final `factorAlignFixed(1)` is
charged by the public maximum centred multiplier 96.  Omitting only that
charge gives `A=30790400854795281556414461404065143344862473115675275131133228385950747` and improves the relative terminal bound by exactly
`log2(96)=6.584962500721` bits.  This remains vacuous: its exact margin
is `-184742405128771689338486768424390860068895268646793188424389672637245601`.  Therefore a non-unit final `intFactor` can only be an
output-interface optimisation, never a recovery of the approximately 129-bit
gap.  It may be used only after a fixed decryption/threshold interface proves
that the retained factor is carried and inverted correctly.

## Candidate screen

All transformations preserve `M=A B^T` exactly on the 10×36 tiered state
matrix.  The 256 basis transformations are an algebraic screen, not HE DAGs.
They cannot be assigned universal bounds until their tensor/relinearization,
factor-alignment and mod-down operations are made explicit.  The only two
complete fixed-API DAGs remain frozen D5-39 Eager/Lazy; both are vacuous.

The best sampled diagonal/permutation basis has coefficient proxy
`2227`, but this is deliberately not interpreted as a
canonical-norm improvement or a certificate.  Direct monomial, conditional
row and Newton constructions are retained as correctly specified candidate
representations; none is presented as a real HE implementation or performance
result in this gate.
