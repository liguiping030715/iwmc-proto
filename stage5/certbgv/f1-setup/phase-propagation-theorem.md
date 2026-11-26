# Conditional phase-propagation theorem

Assume `G_setup` and exact canonical-norm bounds for every public encoding and modulus-switch rounding term. For phases `mu+p e`, preserve semantics by tracking the message scale separately: HElib BGV decrypts after multiplying by `(intFactor*Q)^(-1) mod p` (`src/keys.cpp:1410–1418`). Tensor products update `intFactor <- intFactor_1 intFactor_2 Q mod p` (`src/Ctxt.cpp:1558–1574`); real mod-down uses scale-down/rounding (`src/Ctxt.cpp:393–555`).

Addition is triangular. Public coefficient multiplication is bounded by its canonical encoding norm. A product has error `M_1 E_2+M_2 E_1+pE_1E_2`; relinearization first mod-ups by special primes and then adds `breakIntoDigits` times the switch-key error (`src/Ctxt.cpp:720–840`). Mod-switching adds an explicit rounding term. Applying these relations to every row of `concrete-node-bounds.csv` is valid only with these terms retained.

The final semantic condition is `p*C_dec(intFactor)*E_out < Q_out/2`, rather than a comparison against HElib's heuristic `noiseBound`. The available generic coefficient/canonical conversion has log2 constant 344071, whereas the observed final E0 log2 modulus is about 422.994. Thus this certified coarse route is numerically vacuous before any nonzero encryption error is admitted. A public trace cannot cure this: it describes one run and is not a uniform input bound.
