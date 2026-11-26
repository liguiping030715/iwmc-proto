#include "lazer.h"
#include <stdio.h>
/* Size evaluation only. The dummy modulus is not used for arithmetic. */
static limb_t dummy_limbs[2] = {17, 1};
static const int_t dummy_q = {{dummy_limbs, 2, 0}};
int main(void)
{
  const polyring_t ring = {{.q=dummy_q, .d=64, .nmoduli=5}};
  printf("{\"limb_bytes\":%zu,\"int_header_bytes\":%zu,\"poly_header_bytes\":%zu,"
         "\"sparse_entry_bytes\":%zu,\"d64_two_limb_poly_base_bytes\":%zu,"
         "\"d64_five_moduli_crt_bytes\":%zu}\n",
         sizeof(limb_t), sizeof(int_t), sizeof(poly_t), sizeof(_spolymat_t),
         _sizeof_poly(ring), _sizeof_crtrep_data(ring));
  return 0;
}
