# Conditional threshold correctness theorem

Let the frozen phase bound be A_out and let n bounded added share masks each
have norm at most B_sm in the same norm used by the Kernel-04 certificate.
If the threshold protocol preserves the BGV message congruence and its only
new phase contribution is their sum, then sufficient correctness is

3(A_out+n B_sm) < Q_out/2.

Equivalently B_sm <= floor((Q_out/6-A_out)/n). For n=10 this upper bound is
recorded exactly in feasibility-results.json. This is conditional: it does
not establish that any proposed partial-decryption protocol has exactly this
error form, nor that its shares are private.
