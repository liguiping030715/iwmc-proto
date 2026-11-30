# Remaining obligations

1. Extract and implement exact selected-protocol equations, including
denominator/threshold constants and all p/Q scaling.
2. Prove HElib BGV mapping for centered lift, gcd(Q,p), intFactor, SIMD decode,
ring basis and fixed schedule.
3. Run distributed setup and certify B_sk, B_pk, B_evk, W_valid; regenerate
Kernel-04 bounds when any input changes.
4. Complete simulation proof with explicit Delta and multi-session composition.
5. Implement malicious share validity proofs, setup complaints and abort rules.
6. Bind authorization policy and evaluate server-integrity mechanism.
