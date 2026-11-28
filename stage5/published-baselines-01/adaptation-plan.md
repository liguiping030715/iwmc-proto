# Published-Baselines-01: verified starting point

Every same-function adapter must evaluate q = [V >= 5] AND [2L - V >= 0] on
exactly the documented legal Group-B range. A baseline may exploit that range,
but cannot silently change its domain, output convention, active slot count or
input distribution.

The manifest is a source inventory, not an experiment file. The only completed
runtime experiment remains the local Kernel-04 Stock/Eager/Lazy arithmetic
comparison. No external published method has been compiled, accepted, or timed.

| Candidate | Same-backend route | Blocking fact before timing |
| --- | --- | --- |
| IZ21 | Instantiate comparison for both predicates, then combine bits | Extract exact circuit and prove range/encoding equivalence |
| MMN23 | Reproduce HalfCheck/Paterson--Stockmeyer at reference prime | Derive exact formula and restrictions; author artifact unverified |
| MMN22 | Build SIMD-preserving bivariate interpolation for target table | Obtain source or independently implement every operation |
| MMNFN24 | Report SIMD-compatible and one-hot-slot routes separately | One-hot route loses 1024-way throughput basis |
| JointPoly-D5 | Existing frozen reference | Not external published baseline |

## Result strata

1. **Author reproduction**: build cited artifact unchanged and report native parameters.
2. **Same-backend adaptation**: shared Context/key/input harness; only this supports direct arithmetic/server-time comparison with JointPoly-D5.
3. **Independently optimized comparison**: report security, slots, ciphertext count, depth and output semantics; informative, not controlled head-to-head.

## MP-SPDZ preparation

MP-SPDZ is not an FHE baseline. Before installation, freeze its version and choose
one semi-honest and one malicious protocol. Report preprocessing, online latency,
total communication, party count and corruption model. Do not compare online MPC
time to non-interactive FHE server time without those labels.

## Evidence links

- IZ21 paper: https://imec-publications.be/entities/publication/d2da289a-267d-4628-8a21-755b35601d52
- IZ21 artifact: https://github.com/iliailia/comparison-circuit-over-fq
- MMN23: https://www.jstage.jst.go.jp/article/ipsjjip/31/0/31_288/_article/-char/en
- MMN22: https://doi.org/10.1145/3560827.3563378
- MMNFN24: https://www.jstage.jst.go.jp/article/transfun/E107.A/3/E107.A_2023CIP0010/_article/-char/ja
