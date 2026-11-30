# Published threshold-MHE methods

1. Mouchet et al., Multiparty Homomorphic Encryption from Ring-Learning-with-
Errors, PoPETs 2021, DOI 10.2478/popets-2021-0071. The paper presents an
RLWE/BFV MHE construction in the passive dishonest-majority model, with an
additively shared collective secret. It is not a drop-in proof for the frozen
single-key HElib setup.

2. Mouchet, Bertrand, Hubaux, An Efficient Threshold Access-Structure for
RLWE-Based MHE, Journal of Cryptology 2023, DOI 10.1007/s00145-023-09452-8.
It gives a threshold access structure through re-sharing. Its discussion
explicitly warns that independently masking repeated decryptions of the same
ciphertext leaks the phase unless a re-randomization step is used.

3. Chatel et al., PELTA, CCS 2023. PELTA adds zero-knowledge verification for
malicious MFHE operations. It is relevant to active security but requires its
own commitment/proof and distributed-key generation path.

4. Urban and Rambaud, Robust MPC from Threshold Encryption Based on RLWE,
IACR ePrint 2024/1285. This is a threshold-BFV/robustness candidate under an
honest-majority setting, not evidence that the frozen key material satisfies
its prerequisites.

These sources identify viable families, not an automatic compatibility proof.
