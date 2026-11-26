# Powerful-basis conversion theorem

For `m=5*17*257`, the HElib/Halevi–Shoup powerful-basis conversion factor is `D_m=prod_{l|m} 2/(l tan(pi/(2l)))`.  Since `tan(x)>x` for `0<x<pi/2`, each factor is strictly below `4/pi`.  Hence `D_m<(4/pi)^3<(4/3)^3=64/27<3`; set the rational safe bound `D=3`.

The source implementation mirrors this formula with `2*cotan(pi/(2u))/u` in `src/PAlgebra.cpp:521–527`, but this certificate deliberately uses the rational upper bound rather than that floating value.  Therefore final powerful-basis coefficient magnitude is at most `3||f||_can,infty`.  This replacement is not applied to operations that do not enter the final decryption conversion.
