# Static feasibility comparison (T2)

## Source-level result

The stock HElib high-level multiplier is not a fixed schedule. `Ctxt::multLowLvl` calls `naturalPrimeSet()` for squaring (`Ctxt.cpp:1705`) and computes `commonPrimeSet` through `computeIntervalForMul` and `ModSizeTable::getSet4Size` (`1727–1745`). The interval explicitly consumes `getNoiseBound()` (`1610–1655`). That field is updated from encryption samplers and exact coefficient-dependent mod-switch deltas (`keys.cpp:690–715`; `Ctxt.cpp:471–533`). Thus two candidate-valid ciphertexts can carry different metadata and invoke distinct modulus selections before the actual tensor product.

The relinearizer also always inserts special primes then invokes mod-down (`Ctxt.cpp:720–841`). Its transition is analyzable only after the ordinary prime sets and exact rounding sequence are fixed. A single observed execution is not a proof of such a schedule.

## Consequence

Neither Fixed-Q nor Fixed-Level may be numerically certified from the unmodified high-level API. A fixed backend would need an explicit-prime-set multiplication entry point replacing the calls above, plus an independently bounded client-encryption witness relation. That is not merely a documentation change, and T2's required numerical inputs are not presently complete. Therefore T3/T4/T5 were not run.
