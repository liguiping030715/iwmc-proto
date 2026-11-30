# Terminal bound audit — Tiered D5-39

This audit recomputes terminal values from exact integers.  Correctness uses
the exact predicate `Q - 6A > 0`; decimal logarithms below are explanatory
only.

| route | terminal node | log2(Q) | log2(A) | relative margin `log2(Q/(6A))` |
|---|---:|---:|---:|---:|
| Fixed-Eager | `out` | 107.7849088371 | 234.1574472918 | -128.9575009555 |
| Fixed-Lazy | `out_relin` | 107.7849088371 | 240.7424097925 | -135.5424634562 |

The Lazy-to-Eager terminal ratio is `96`.  This is approximately
`96`, and Lazy is therefore **worse**, not better, under this conservative
universal propagation model.

## Origin of the 96-fold terminal difference

The executed eager schedule relinearizes and factor-aligns each `Z0..Z3`
before their final linear sum.  Its final `out` is a two-component linear
addition and requires no final key-switch.

The executed lazy schedule keeps `Z0..Z3` three-component through `out`, then
performs `out_relin = reLinearizeFixed(out)` and calls
`factorAlignFixed(1)`.  The fixed API's public worst-case centered alignment
multiplier is 96.  At that point the relinearization additive terms are much
smaller than the accumulated raw phase, so this additional factor dominates
and gives the observed ratio.  Runtime latency and the universal phase bound
therefore point in different directions: lazy has fewer key switches, but its
final factor alignment enlarges the conservative bound.

## Minimum margins

* Eager minimum absolute margin: `V1` (`-218758411943945862113167561381109485471538568700781309496402970896617599`).
* Lazy minimum absolute margin: `out_relin` (`-17735270892362082176494729768741522566640504944581700013170329852629171391`).

Both terminal margins are negative.  This audit corrects any earlier wording
that characterized Lazy as having a better universal terminal bound.  It does
not invalidate the previously observed honest-execution correctness.
