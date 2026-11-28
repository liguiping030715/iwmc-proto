# Kernel-04 independent ordinary-correctness certificate

This verifier uses only exact Python integers. It rechecks every emitted node's `Q-6A` field and strict `6A<Q` predicate. The final ordinary modulus is `4596852585800067356049569657199862860600636866561` and the final certified phase bound is `23358512594556443285302630024956401`. Hence the exact remaining budget is `(Q-6A)/6 = 4596852585799927204974002318540151044820487128155/6`; its integral lower budget is `766142097633321200829000386423358507470081188025`. The smallest absolute emitted margin is at `joint_output`: `4596852585799927204974002318540151044820487128155`.

This is only a preliminary arithmetic budget for future flooding or threshold work. It does **not** establish threshold decryption, statistical smudging, or their security.
