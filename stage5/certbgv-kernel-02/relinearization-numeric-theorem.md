# Numeric relinearization bound

For three digits, `D_j <= N(Q_j-1)/2`, raw evaluation-key error `<=2^20`, and special product P, the explicit key-switch contribution is `ceil(193/P * sum D_j 2^20) = 1418280150139663`. The two-part rounding candidate is `N*193*(1+4096)/2 = 6477586432`. Hence `B_relin <= 1418286627726095` under the stated fixed-path preconditions. This is conditional, not a claim about un-certified fresh clients.
