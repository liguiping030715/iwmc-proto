# Frozen weighted multilabel functionality

Inputs are K labelled institutions, public nonuniform weights, a public image
and class set, and private ternary labels per image/class. The intended
function computes weighted coverage and weighted consensus for every requested
image/class and releases only the authorized final decision vector.

K is not the threshold committee size n. Two deployment cases are retained:
(A) institutions are both label owners and key holders; (B) an independent
key-management committee holds threshold shares. This study selects a
synchronous, static-malicious security-with-abort target for first
implementation: n=3f+1, up to f static corruptions, and decryption threshold
t+1=2f+1. Output authorization is bound per session. No equal-weight,
single-label, or semi-honest downgrade is made.
