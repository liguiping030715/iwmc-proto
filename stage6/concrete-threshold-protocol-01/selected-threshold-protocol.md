# Selected threshold protocol

Primary route: ePrint 2025/712 BGV threshold FHE, restricted initially to
synchronous delivery and static malicious corruptions with n=3f+1 and at most
f corrupt parties. It preserves noninteractive homomorphic evaluation after
distributed setup, but its output phase includes preprocessing and authenticated
threshold interaction. It is therefore pure HE for evaluation, not a
noninteractive pure-HE output phase.

Why selected: it is BGV-specific and supplies a DKG, threshold decryption,
key-switching/preprocessing and malicious-share framework. It supersedes a
direct flooding retrofit. Required changes: new DKG, collective public/eval
keys, verification commitments/proofs, authorization gate and a regenerated
arithmetic certificate. No modulus expansion is approved in this stage.

Reference fallback: HE-to-MPC output conversion. It is explicitly not called
pure FHE and has independent security/communication costs.
