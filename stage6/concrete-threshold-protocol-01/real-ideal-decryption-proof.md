# Real/ideal decryption proof skeleton

The adversary observes public/evaluation keys, accepted input ciphertexts,
authorized output ciphertext, corrupt shares, honest decryption messages,
final plaintext and prior outputs. Let ct=(c0,c1) and let the selected
threshold sharing reconstruct s. A raw share of c0+c1 si exposes a linear
relation; the ePrint 2025/712 introduction explicitly notes that repeated
shares can recover secret information.

Selected-path simulator: obtain only the authorized plaintext from the ideal
functionality; simulate commitments/ZK proofs by their simulator; use the
protocol preprocessing randomizers and its encryption-of-zero/key-switch
mechanism to simulate honest online messages. The secret-dependent translation
Delta is therefore the difference between the real secret-share contribution
and the simulator's masked/preprocessed contribution, expressed in the
protocol's declared ring/norm. It is NOT A_out.

This is a proof plan, not a completed reduction. Completion requires copying
the exact Protocol 5 message equations, proving their HElib centered-lift and
intFactor mapping, and instantiating all mask/error bounds. Therefore concrete
privacy remains UNVERIFIED.
