# Fixed backend source map

- `Ctxt.cpp:1610–1678`: `noiseBound`-based interval and natural prime set.
- `Ctxt.cpp:1702–1745`: high-level multiplication unconditionally selects that set.
- `Ctxt.cpp:720–841`: relinearization, special-prime mod-up/down, digit and key-switch path.
- `Ctxt.cpp:465–533`: coefficient-dependent mod-down delta and rounding accounting.

No patch was made: T2 did not justify a candidate fixed numerical schedule.
