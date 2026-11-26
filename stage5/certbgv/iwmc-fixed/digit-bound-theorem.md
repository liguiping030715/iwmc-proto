# Digit bound

For each actual key-switch digit, centered coefficient representatives lie in `[-floor(Q_i/2),floor(Q_i/2)]`. This yields a deterministic, but deliberately conservative, canonical bound `N floor(Q_i/2)` for each digit polynomial. It is not replaced by a sampled digit. Applying it requires a fixed active normal modulus at each key switch, which stock `multLowLvl` does not provide.
