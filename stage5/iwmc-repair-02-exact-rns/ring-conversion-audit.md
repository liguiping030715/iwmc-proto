# Ring conversion audit

BGV uses the degree-16384 cyclotomic coefficient ring. Existing LaZer uses
degree 64.  There is no asserted multiplicative embedding between these
rings.  A valid Full-RNS proof must instead use a public integer matrix for
each BGV multiplication/encoding operation and split 16384 coefficients into
256 LaZer polynomials.  This fixes the semantic conversion but leaves two
implementation obligations: certify centered-RNS representatives and make
the q_zk no-wrap interval explicit for every matrix/quotient coordinate.

The frozen generated header fixes `q_zk=79228162514264337593543951101`
(about 2^96), degree 64, 800 original s1 polynomials, and exact norm blocks
of 256 polynomials.  It contains no generated Full-RNS quotient relation.
Thus the current backend cannot be claimed to support this route unchanged.
