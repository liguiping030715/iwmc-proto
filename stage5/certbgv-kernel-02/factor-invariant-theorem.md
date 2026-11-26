# Factor invariant

HElib BGV maintains `Phi(C)=f_C Q m (mod p)`. In `tensorProduct` (`Ctxt.cpp:1570–1574`), with a fixed ordinary modulus Q, `f_out=Q f_C f_D (mod p)`. The canonical integer lift M* is the representative of m before HElib's `balanced_MulMod` inserts the Q-mod-p factor into the ciphertext (`keys.cpp:726–729`); M* itself is not silently Q-scaled. Fixed-factor addition is permitted only after equality is checked.
