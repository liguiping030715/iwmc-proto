# Ordinary fixed mod-down theorem

For an exact-BGV ciphertext with ordinary modulus `Q=S Q'`, `DoubleCRT::scaleDownToSet` first reconstructs `delta` modulo `S` and adjusts each coefficient by a multiple of `S` so that `delta ≡ 0 (mod 193)` (`DoubleCRT.cpp:1464–1512`). It then replaces every part by `(c-delta)/S` exactly. Thus `delta ≡ c (mod S)` and the division is integral; plaintext congruence is retained because `delta` is divisible by `193`. For centered representatives the code's balancing rule gives `|delta_k/S| ≤ p/2`. A standard two-part phase bound is therefore

`A_out ≤ A_in/S + N p (1+B_sk)/2`.

With `N=16384`, `p=193`, and `B_sk=4096`, the additive term is exactly `6477586432`. This theorem applies to the real scale-down branch (the degenerate drop branch is disabled by `if (0 && ...)` in `Ctxt.cpp`). HElib's floating conversion is used only for the diagnostic `noiseBound` estimate after the integer transformation; it is not an arithmetic premise.

For a fused relinearize-and-down path the conditional recurrence used here is `A_out ≤ (A_raw+B_ks)/S+B_round`, provided the key-switch relation is established at the source ordinary level and the subsequent cleanup invokes this same integer scale-down once.
