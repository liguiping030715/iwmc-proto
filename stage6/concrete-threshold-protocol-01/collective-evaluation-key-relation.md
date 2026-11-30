# Collective evaluation-key relation

For the selected BGV route, evaluation material must satisfy the scheme's
collective relation for s squared to s under the declared digit decomposition.
Each published component needs a verifiable relation to committed secret
shares and bounded error. HElib special-prime mod-up/down and digit
decomposition remain part of that relation; a generic RLWE key-switching
statement is insufficient.

Mapping obligation to CertBGV: prove that the resulting collective key has
the same public prime sets, digit moduli, centered-lift convention and
post-relinearization phase convention as Kernel-04. Until then,
B_evk and the fixed-schedule certificate are UNVERIFIED for distributed setup.
