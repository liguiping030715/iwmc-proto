# Stage 6 arithmetic interface and remaining security obligations

The frozen arithmetic interface supplies the fixed public `primeSet`, `intFactor`, and the conditional ordinary phase certificate `(Q_out, A_out, B_extra)`. A later threshold or flooding stage must independently establish its own secret-share distribution, smudging distribution, statistical-distance bound, no-wrap condition, and composition theorem. `B_extra` is an ordinary-correctness budget only; it is not a share-noise, flooding, or threshold-security bound.
