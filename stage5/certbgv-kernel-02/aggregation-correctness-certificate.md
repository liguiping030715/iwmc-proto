# Conditional aggregation certificate

Under W_valid and the fixed-Q cleanup path, `A_L<=10A_fresh` and `A_V_raw<=10A_fresh^2`. Lazy applies one relinearization after raw addition, yielding `A_V_lazy<=A_V_raw+B_relin`. The emitted ledger verifies positive margins against the normal six-prime Q only. Eager has a valid conservative bound `A_V_raw+10B_relin`; no claim is made that Lazy has lower universal noise.
