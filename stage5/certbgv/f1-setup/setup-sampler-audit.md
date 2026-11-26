# Setup sampler audit

## Recovered construction

The independent F1 probe rebuilt the same E0 ContextBuilder request (`m=21845,p=193,r=1,bits=300,c=3`) and `GenSecKey(); addSome1DMatrices()`. It produced 35 switching matrices, each with 3 columns: 105 RLWE error polynomials. Together with one secret-key sample and one public-key RLWE error, the minimum setup union is 107 sampled error/secret objects; this does not count ephemeral encryption errors.

* `src/keys.cpp:1139–1155`: `GenSecKey` calls `sampleSmallBounded` when `skHwt=0`.
* `src/keys.cpp:1159–1270`: every key-switch column is made by `RLWE1`; `context.getDigits().size()` gives three columns.
* `src/keys.cpp:20–48`: `RLWE1` calls `sampleGaussianBounded`, after scaling sigma by `sqrt(m)` in the non-power-of-two case.
* `src/sample.cpp:342–405,445–509`: bounded samplers resample against `embeddingLargestCoeff` using `double`; comments say the bound “should be good with probability at least 1/2”. A failure after 1000 attempts aborts.

The returned nominal bounds are `B_sk=sqrt(N ln N/2)=281.949754` and `B_gauss=3.2*m*sqrt(ln N)=217760.334877`; the 3-column key-switch ledger reports `log2(noiseBound)=25.3248`, which includes p=193 scaling. These are **not** certified tail bounds: the acceptance predicate and its embedding computation are floating-point, and this audit has no interval/error proof for it.

## Good event and probability status

Define `G_setup(B_sk,B_pk,B_evk)` to mean that the actual canonical norms of the secret key, public-key RLWE error, and all 105 key-switch RLWE errors are bounded by the stated values. Conditional on `G_setup`, the phase theorem is deterministic. For epsilon targets 2^-40, 2^-64, 2^-80 and 2^-128, `Pr[not G_setup]` is **UNVERIFIED**: a single-coefficient tail is neither supplied nor substituted for the 107-object union. No distribution-changing bounded sampler or hybrid is introduced in F1.
