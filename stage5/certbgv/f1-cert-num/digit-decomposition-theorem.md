# Digit decomposition and rounding

The actual context uses three key-switch digits `[6,7]`, `[8,9]`, `[10,11]`. For digit modulus `Q_i`, centered digit coefficients lie in `[-floor(Q_i/2), floor(Q_i/2)]`; therefore the deterministic standard-basis canonical bound is `N floor(Q_i/2)`. This is a valid but coarse support bound.

The frozen implementation performs key-switch mod-up and mod-down in `Ctxt.cpp`; the current trace records one execution only. It does not prove that every legal ciphertext takes the same prime-set and rounding path. Special primes seen transiently in a Ctxt must not be treated as final decryption modulus.
