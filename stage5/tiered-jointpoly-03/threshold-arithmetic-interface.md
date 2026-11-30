# Tiered D5-39 arithmetic interface — incomplete

The full fixed single-key paths have now been tested against every raw ternary
input, but they do not yet supply a universal phase-bound certificate.  Thus
the only safe Stage-6 handoff is structural:

* ring and plaintext parameters: `m=21845`, `p=193`, `r=1`, 1024 slots;
* current full Eager path: 39 ciphertext-ciphertext products and 39 effective
  relinearizations;
* current full Lazy path: 39 ciphertext-ciphertext products and 28 effective
  relinearizations;
* both routes retain two ciphertext components at the final output and expose
  a public correction factor of one immediately after each explicit fixed
  operation.

`B_sk`, `B_pk`, `B_evk`, `W_valid`, `Q_out`, `A_out`, and `B_extra` are
**not exported**. They require the still-missing exact integer propagation for
the tiered schedule. Single-key correctness experiments do not establish a
distributed-setup or threshold-decryption theorem.
