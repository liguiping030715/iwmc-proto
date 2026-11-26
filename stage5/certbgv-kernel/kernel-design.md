# Fixed-modulus kernel design

The isolated HElib overlay adds `Ctxt::multiplyByFixed(other,fixedSet)`. It rejects empty operands, context/key/plaintext-space disagreement, any non-BGV ciphertext, prime-set mismatch, and `intFactor` mismatch. With these public preconditions it invokes HElib's existing `tensorProduct` directly. It never calls `naturalPrimeSet`, `commonPrimeSet`, `multLowLvl`, or `reLinearize`. Thus a two-component product is retained as an unrelinearized three-component ciphertext at the supplied normal prime set.

The harness generates a minimal certified-style setup (`GenSecKey(p,1)` plus one `s^2 -> s` matrix) and compares Eager versus Lazy square accumulation for normalized equal weights.
