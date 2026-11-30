# Candidate protocols

A. Traditional masked partial decryption: each participant emits a partial
phase plus fresh bounded mask. It has a conditional numerical interval below,
but is incomplete until the exact secret-dependent shift and composition proof
are defined.

B. Collective key switching / public output switching: switch the final
ciphertext to a receiver key within a published MHE system. This avoids exposing
a raw partial decryption to the output receiver, but needs threshold DKG,
collective evaluation keys, and a proof that the existing arithmetic key
material can be replaced. Status: requires re-keying.

C. Published threshold-FHE decryption with robustness or verifiable shares:
candidate only. It may avoid this specific large-uniform-mask interface but
does not apply to the frozen one-key setup without a new distributed setup.

D. FHE plus MPC output conversion: a conservative fallback with different
interaction and assumptions. It is not a pure-FHE output mechanism.

Only A has a numeric interval calculated from the frozen margin. None is
implemented or claimed secure in this stage.
