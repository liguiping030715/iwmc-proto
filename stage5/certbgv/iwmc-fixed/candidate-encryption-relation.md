# Candidate encryption relation (T1)

Frozen HElib BGV encryption states (`keys.cpp:671–729`) that `c = r*pk + p*(e0,e1) + (M*,0)`, with `p=193`, `intFactor=1`, and `pk` an encryption of zero. Thus under secret `(1,s)`, the integer phase is `M* + p(r e_pk + e0 + s e1)`. This is the candidate relation for `W_valid`; it is exact modulo the active ciphertext modulus.

The resulting fresh canonical phase bound is `A_fresh <= ||M*|| + 193(B_r B_pk + B_e0 + B_sk B_e1)`. The certified Setup supplies `B_sk=2^12` and `B_pk=2^20`; it does **not** certify fresh client values `B_r,B_e0,B_e1`. Therefore the relation is exact but its all-input numerical budget remains conditional.
