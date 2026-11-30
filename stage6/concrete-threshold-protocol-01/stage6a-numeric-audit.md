# Stage 6A numeric audit and correction

The frozen Kernel-04 identity is exact: B_extra=(Q_out-6 A_out)/6. Stage
6A then assumed, only for a same-unit toy model, n=10 additive masks and set
B_share=floor(B_extra/10). For lambda=80 and one session, its own formula is

floor((2 B_share+1)/2^80),

whose logarithm is 76.746304... . It is consistent with the simple
approximately 2^76.746 calculation. The earlier prose reference to
approximately 2^106.7 was a transcription error and is corrected here without
modifying the historical Stage6A artifact.

More importantly, this number is not yet a canonical-norm bound. Stage6A did
not prove whether B_sm was before or after the BGV p multiplier, nor a
coefficient-to-canonical conversion for masks. No factor p, N, or 3 may be
silently inserted. The selected protocol must state its error units first.
