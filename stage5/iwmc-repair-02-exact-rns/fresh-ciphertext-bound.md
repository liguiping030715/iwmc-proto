# Fresh-ciphertext-bound compatibility

The original fresh-ciphertext theorem is conditional on extracting the same
bounded `r,eprime,e1,pos,neg` that satisfy the BGV equation.  The exact-RNS
relation would supply a stronger premise only after (a) a new LaZer extractor
is parameterized for the enlarged witness and quotient blocks, and (b) its
norm loss/no-wrap bounds are proven.  No such extractor parameters or proof
exist here.  Therefore the old noise theorem is unchanged, but cannot be
claimed as a repaired-input-proof consequence.
