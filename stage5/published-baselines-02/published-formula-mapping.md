# Published-baseline mapping

The common functionality is q=[x+y>=5] AND [x>=3y] over x,y>=0 and x+y<=10.
For a range-aware Separate baseline, V=x+y and T=x-3y.  The legal state set
gives V={0,...,10} and T={-30,...,10}.  Thus P_cov is the unique finite-field
interpolant of the threshold V>=5 on 11 points, while P_agr is the unique
interpolant of T>=0 on 41 points.  The script verifies both exactly in F_193.

This is an independent functional specialization, not an IZ21/MMN23 author
reproduction.  Any published method must be mapped to this predicate without
adding encrypted public constants, rotations, or input conversions for
convenience.  The degree lower bound only applies to a univariate arithmetic
circuit over the independent input T; it is not a global lower bound for all
two-variable circuits.
