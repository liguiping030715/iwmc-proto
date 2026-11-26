# Setup certification audit

The exact trace backend computes `T_k=Tr((f fbar)^k)` by NTL big-integer ring multiplication modulo `Phi_m` and the exact Ramanujan formula `Tr(sum a_i X^i)=sum a_i c_m(i)`. It does not use FFT. For every certified candidate, `max_sigma |sigma(f)|^(2k) <= T_k`; thus `T_k <= B^(2k)` certifies canonical infinity norm at most B.

F1 recovered 35 switching matrices with 3 RLWE columns each, hence 105 evaluation-key errors. Existing generated keys cannot be retrospectively certified: those errors are hidden inside public key-switch relations. The isolated diagnostic samples exactly the original HElib bounded sampler and certifies the resulting candidate before RNS use. Enforcing this for fresh secret/public/evaluation-key material constitutes an additional rejection filter and therefore a `F_setup`-hybrid / conditional honest-key model. Its acceptance probability and distributional RLWE impact are not proven here. No key or error polynomial is emitted.
