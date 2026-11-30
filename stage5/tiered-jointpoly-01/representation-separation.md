# Representation separation

Raw ternary inputs: the frozen tiered predicate has exact canonical degree 20
and therefore binary multiplication depth at least 5. Global weighted counts:
the same function viewed as a bivariate polynomial on weighted counts has
degree 22. Tiered counts: a tensor-Newton representation has total degree at
most 10. These are different input representations; no degree comparison
between them alone proves an HE cost advantage.

The specified staged circuit may have depth 5. This matches the raw-input
lower bound only for a circuit that first forms tier statistics through input
squares. It does not prove a globally optimal circuit in every representation.
