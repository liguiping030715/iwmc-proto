/* Thin experimental accessors for the pinned native proof codec.
 * Decode is used only on self-generated benchmark buffers here. This
 * wrapper does not add hostile-input length checks to the upstream coder.
 */
void iwmc_tbox_encode (uint8_t *out, size_t *len, polyvec_t tA1, polyvec_t tB,
                      polyvec_t h, poly_t c, polyvec_t z1, polyvec_t z21,
                      polyvec_t hint, polyvec_t z3, polyvec_t z4,
                      const lnp_tbox_params_t params)
{
  _lnp_tbox_encproof(out,len,tA1,tB,h,c,z1,z21,hint,z3,z4,params);
}
int iwmc_tbox_decode (size_t *len, const uint8_t *in, polyvec_t tA1,
                     polyvec_t tB, polyvec_t h, poly_t c, polyvec_t z1,
                     polyvec_t z21, polyvec_t hint, polyvec_t z3, polyvec_t z4,
                     const lnp_tbox_params_t params)
{
  return _lnp_tbox_decproof(len,in,tA1,tB,h,c,z1,z21,hint,z3,z4,params);
}
