# Lazy aggregation theorem

For equal public weights, fixed tensor products have the same BGV correction factor because every input has the same fixed modulus and `intFactor`. Componentwise addition therefore preserves `Phi(V_raw)=sum_i w_i Phi(C_i)^2`; the bound is `A_V_raw <= sum_i |w_i| A_i^2`. Eager relinearizes each square, while Lazy adds the ten three-component squares and applies the same `s^2 -> s` relation once. This proves functional equivalence under the stated alignment preconditions, not equality of their final noise bounds.
