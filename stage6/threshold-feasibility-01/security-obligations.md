# Remaining security obligations

- Specify a threshold DKG and prove its key distribution is compatible with
  the FHE/RLWE assumption and frozen arithmetic parameters.
- Bind one final ciphertext, epoch, output recipient, and authorization set.
- Identify the exact secret-dependent translation delta and prove its L1 bound
  for all accepted executions.
- Prove share masking/re-encryption composition across sessions; avoid the
  repeated-decryption leakage identified in threshold-MHE literature.
- Add active share correctness, authentication, complaint, abort and
  availability mechanisms.
- Re-evaluate RLWE security if any modulus, ring dimension, key distribution,
  or output conversion is changed.
