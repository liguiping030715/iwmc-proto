# D5-39 circuit integrity and implementation scope

The supplied DAG is pinned by SHA-256
`638b9f03b48ef5f759841326df4a4f6b00eeae613e3d6c65e9771d50313d0c3b`.
`independent-dag-verifier.py` is an independent F_193 interpreter: it does
not use the original construction code or its operation ledger.

For inputs `(a_x,a_y) in { (x,y): x+y <= 3 }` and
`(b_x,b_y) in { (x,y): x+y <= 7 }`, it verifies

```
F = [5(a_x+a_y)+b_x+b_y >= 11] [5a_x+b_x >= 3(5a_y+b_y)].
```

The verification enumerates all 360 tier states and all 3^10 = 59,049 raw
ternary vectors.  It independently counts 29 ciphertext-ciphertext products
in the decision DAG at depth 4.  Deriving four encrypted tier counts from ten
raw labels contributes ten squares at depth one, yielding 39 products and
full depth five.

`tiered_stock.cpp` is a real HElib 2.3.0 implementation of this exact DAG;
it does not precompute encrypted statistics in plaintext. `tiered_raw.cpp`
derives the four counts with `(z^2+z)/2` and `(z^2-z)/2` inside BGV, then calls
the same D5-39 evaluator.

## Fixed-arithmetic status

`tiered_fixed.cpp` is intentionally a negative control: every product uses
the verified fixed APIs but holds every operation at the top ordinary prime
set.  HElib reaches `Decrypting with too much noise`. Consequently it is not
a fixed-level schedule and cannot support a CertBGV universal certificate.
The native per-node trace is kept as the only input to subsequent schedule
construction; it is not retroactively labelled a public schedule.
