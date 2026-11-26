# Fixed mod-up/down

A fixed relinearization first extends Q to PQ using only the public special-prime set P, then decomposes and key-switches, then calls mod-down to the explicit normal set Q. Stock `reLinearize` adds specials but does not itself perform the final cleanup; `cleanUp/dropSmallAndSpecialPrimes` must therefore be part of the explicit fixed path. The candidate two-part rounding bound applies only after this shape condition.
