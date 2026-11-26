# Actual decryption basis

`src/internal_symbols.h:17` fixes `DECRYPT_ON_PWFL_BASIS = true`.  The E0 context has non-power-of-two `m=21845`; therefore `src/keys.cpp:1387–1401` calls `PowerfulDCRT::dcrtToPowerful` and `powerfulToZZX` before plaintext reduction.  `src/Ctxt.cpp:121–124` likewise selects `PAlgebra::getNormBnd()` for this path.  This establishes applicability only to the final decryption-basis conversion.  Ciphertext multiplication, digit decomposition, switching and mod-down remain governed by their own standard-basis/rounding relations.
