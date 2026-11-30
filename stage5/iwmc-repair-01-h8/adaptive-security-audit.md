# Adaptive security audit

The public statement contains `pk`, both ciphertext components, `E`, all
parameter hashes, case/channel binding, and the canonical ciphertext digest.
The witness contains the encryption randomness and errors plus ternary/slack
coordinates.  The projection seed is generated from `tA1 || statement` only
after the first message.  This ordering blocks precomputation against one
fixed row set, but does not make the 256-bit SHAKE expansion information-
theoretically random.

An adversary may choose a ciphertext and witness before proving, query the
random oracle, and grind first messages.  A sound proof needs an explicit ROM
reduction that accounts for these queries, the LaZer knowledge error, and the
MSIS extraction loss.  The existing documents supply a conditional game
sketch; they do not supply a QROM proof.  This audit makes no QROM claim.

No found toy kernel vector is a frozen-protocol attack: to become one it must
also satisfy the exact six-prime ciphertext equations, all witness L2 and
ternary constraints, `A1*s1=tA1`, transcript checks, and frozen `verify_v3`.
