# Canonical plaintext lift (T1)

Let `R=Z[X]/Phi_21845(X)` and `R_193=R/193R`. Since `m=5*17*257` is square-free, the powerful basis used by HElib is an integral basis of rank `N=16384`; reduction modulo 193 gives a coordinate isomorphism to `R_193`. For any slot vector `z in {-1,0,1}^1024`, HElib `EncryptedArray::encode` computes an element `m in R_193` (`EncryptedArray.cpp:358–369`). Write its unique powerful coordinates modulo 193 and choose the centered residues `a_j in [-96,96]`. Then `M*=sum a_j b_j` reduces to `m` modulo 193.

Every complex embedding of a powerful-basis monomial has absolute value one. Hence `||M*||_can <= sum_j |a_j| <= 96N = 1,572,864`. This is a universal algebraic lift statement; it is independent of observed samples. The implementation probe separately verified 70 encoding/decode round trips, including all 66 representative states.
