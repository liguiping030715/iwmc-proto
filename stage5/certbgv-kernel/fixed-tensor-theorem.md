# Fixed tensor theorem

Condition on matching public context, public key, plaintext space, `intFactor`, and normal `fixedSet`. `tensorProduct` multiplies all ciphertext parts and combines equal secret-key handles. Therefore its decryption phase satisfies `Phi(C tensor D)=Phi(C)Phi(D) (mod Q)` at the unchanged `Q=product(fixedSet)`. Canonical-norm submultiplicativity gives `A_raw <= A_C A_D`. The implementation enforces precisely these preconditions before calling the existing tensor primitive.
