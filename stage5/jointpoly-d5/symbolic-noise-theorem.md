# F0 symbolic canonical-norm propagation

Let `||.||can` be canonical-embedding infinity norm and `M(v)` the norm of a slot encoding. Scalar slot bounds are not used as ring bounds. The fresh symbolic error is `B_fresh=C_enc(B_e0+B_u B_pk_error+B_e1 B_sk)`.

For phases `m+p e`, propagate the actual 30-multiplication/5-depth graph with `E_mul <= M(m1)E2+M(m2)E1+pE1E2+E_relin`, `E_relin <= Gamma_ks B_evalkey_error+E_ks_round`, ciphertext-plaintext `E_cp <= M(a)E+E_cp_round`, and modulus-switch `E_ms <= rho E+E_ms_round`. `intFactor` remains inside `C_dec(intFactor)`.

The measured final arithmetic modulus has `log2 Q=422.994`. Necessary ordinary correctness is `log2(C_dec E_out)<414.402`. Before output error, the K=10 uniform-flooding ceiling is `411.080` bits. The p=193 scale costs `log2(193)=7.592` bits relative to an unscaled phase.

The E0 phase observation and HElib diagnostics are finite-run evidence only. They are not a bound over legal malicious inputs. Required sampler, key, decomposition, rounding and secret-translation constants remain symbolic, so this is a parameterized theorem rather than a strict numerical feasibility proof.
