# Distributed setup interface

The selected route requires genuine DKG, not generating a complete secret and
splitting it afterwards. It must output: a Shamir sharing of s; collective
public key; public verification keys/commitments for shares; collective
squared-secret to secret relinearization material; and a fixed declaration of
ordinary prime chain, special primes, digit groups, plaintext modulus and
intFactor convention.

Kernel-04 bounds B_sk=2^12 and B_error=2^20 are conditional bounds for its
certified single setup. They do not prove that a new DKG produces the same
B_sk, B_pk, B_evk or W_valid. Interface obligation: prove the selected DKG
gives bounds no larger than the arithmetic certificate inputs, or regenerate
the 33-node certificate. A trusted-dealer split is permitted only as a local
correctness prototype and carries no distributed-security claim.
