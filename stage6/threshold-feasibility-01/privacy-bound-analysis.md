# Uniform-mask privacy calculation

For independent integer coefficients U_j uniform on [-B,B], translation by
integer delta has exact total variation distance

TV(U,U+delta)=1-product_j max(0,1-|delta_j|/(2B+1)).

Hence TV <= min(1, ||delta||_1/(2B+1)) and also
TV <= min(1, N||delta||_infinity/(2B+1)). With S outputs, a union bound
replaces lambda by lambda+ceil(log2 S). These are distribution facts, not a
proof that the protocol's secret-dependent shift has any particular bound.
At least one independently sampled mask unknown to the adversary is necessary,
but insufficient by itself for adaptive/malicious security.
