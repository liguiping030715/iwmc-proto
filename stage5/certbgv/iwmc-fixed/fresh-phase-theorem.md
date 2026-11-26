# Fresh phase theorem

For every candidate encryption witness satisfying `||r||<=B_r`, `||e_pk||<=2^20`, `||e0||<=B_e0`, `||e1||<=B_e1`, `||s||<=2^12`, and the canonical lift bound `||M*||<=1,572,864`, the exact public-key relation yields

`||phase(c)-M*||_can <= 193(B_r 2^20+B_e0+2^12 B_e1)`.

This follows from submultiplicativity of the canonical infinity norm and the frozen encryption relation. It is a conditional theorem because this run did not yet certify the fresh client samples or connect them to a migrated ZKP witness relation.
