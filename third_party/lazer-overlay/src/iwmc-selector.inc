/* Experimental exact specialization for public coordinate selectors.
 * Included in pinned lnp-tbox.c after the static function declarations.
 * No new proof relation or challenge is introduced. Caller MUST bind this
 * public descriptor in its initial statement hash. One context per thread.
 * Es[i] selects s1[start[i]:start[i]+n[i]], Em/v are zero. Each binary row
 * selects one core OR message polynomial, or is zero. Repeated variables
 * in binary rows are rejected so sparse matrices have unique indices.
 */
static inline void _diag (unsigned int *, unsigned int *, unsigned int, unsigned int);
static _Thread_local lnp_tbox_params_srcptr _iwmc_selector_params;
static _Thread_local const unsigned int *_iwmc_norm_starts;
static _Thread_local const int *_iwmc_bin_core;
static _Thread_local const int *_iwmc_bin_message;

static int
_iwmc_selecting (const lnp_tbox_params_t params)
{ return _iwmc_selector_params == params; }

int
iwmc_tbox_set_selectors (const lnp_tbox_params_t params,
                         const unsigned int *norm_starts,
                         const int *binary_core, const int *binary_message)
{
  const unsigned int core = params->tbox->m1 - params->Z;
  const unsigned int message = params->tbox->l;
  unsigned int i, j;
  if ((params->Z && norm_starts == NULL)
      || (params->nbin && (binary_core == NULL || binary_message == NULL)))
    return 0;
  for (i=0; i<params->Z; i++)
    if (norm_starts[i] > core || params->n[i] > core - norm_starts[i]) return 0;
  for (i=0; i<params->nbin; i++)
    {
      if (binary_core[i] < -1 || binary_message[i] < -1) return 0;
      if (binary_core[i] >= 0 && (unsigned int)binary_core[i] >= core) return 0;
      if (binary_message[i] >= 0 && (unsigned int)binary_message[i] >= message) return 0;
      if (binary_core[i] >= 0 && binary_message[i] >= 0) return 0;
      for (j=0; j<i; j++)
        if ((binary_core[i] >= 0 && binary_core[i] == binary_core[j])
            || (binary_message[i] >= 0 && binary_message[i] == binary_message[j]))
          return 0;
    }
  _iwmc_selector_params = params;
  _iwmc_norm_starts = norm_starts;
  _iwmc_bin_core = binary_core;
  _iwmc_bin_message = binary_message;
  return 1;
}

void iwmc_tbox_clear_selectors (void)
{
  _iwmc_selector_params = NULL;
  _iwmc_norm_starts = NULL;
  _iwmc_bin_core = _iwmc_bin_message = NULL;
}

static int
_iwmc_selector_inputs_ok (polymat_ptr Es[], polymat_ptr Em[], polyvec_ptr v[],
                          polymat_ptr Ps, polymat_ptr Pm, polyvec_ptr f,
                          const lnp_tbox_params_t params)
{
  unsigned int i;
  if (!_iwmc_selecting (params)) return 1;
  if (Ps != NULL || Pm != NULL || f != NULL) return 0;
  for (i=0; i<params->Z; i++)
    if ((Es != NULL && Es[i] != NULL) || (Em != NULL && Em[i] != NULL)
        || (v != NULL && v[i] != NULL)) return 0;
  return 1;
}

static void
_iwmc_binary_values (polyvec_t out, polyvec_t core, polyvec_t message,
                      const lnp_tbox_params_t params)
{
  unsigned int i;
  polyvec_set_zero (out);
  for (i=0; i<params->nbin; i++)
    if (_iwmc_bin_core[i] >= 0)
      poly_set (polyvec_get_elem(out,i), polyvec_get_elem(core,_iwmc_bin_core[i]));
    else if (_iwmc_bin_message[i] >= 0)
      poly_set (polyvec_get_elem(out,i), polyvec_get_elem(message,_iwmc_bin_message[i]));
}

static void
_iwmc_binary_transpose (polyvec_t out, polyvec_t input, int message,
                         const lnp_tbox_params_t params)
{
  const int *indices = message ? _iwmc_bin_message : _iwmc_bin_core;
  unsigned int i;
  polyvec_set_zero (out);
  for (i=0; i<params->nbin; i++)
    if (indices[i] >= 0)
      poly_set (polyvec_get_elem(out,indices[i]), polyvec_get_elem(input,i));
}

static void
_iwmc_norm_values (polyvec_t out, polyvec_t core, unsigned int block,
                    const lnp_tbox_params_t params)
{
  unsigned int j;
  for (j=0; j<params->n[block]; j++)
    poly_set (polyvec_get_elem(out,j),
              polyvec_get_elem(core,_iwmc_norm_starts[block]+j));
}

static void
_iwmc_norm_transpose (polyvec_t out, polyvec_t input, unsigned int block,
                       const lnp_tbox_params_t params)
{
  unsigned int j;
  polyvec_set_zero (out);
  for (j=0; j<params->n[block]; j++)
    poly_set (polyvec_get_elem(out,_iwmc_norm_starts[block]+j), polyvec_get_elem(input,j));
}

static void
_iwmc_selector_binary_equation (
    spolymat_ptr R2i[], spolyvec_ptr r1i[], poly_ptr r0i[],
    spolymat_ptr R2i2[], spolyvec_ptr r1i2[], poly_ptr r0i2[],
    spolymat_ptr R2t, spolyvec_ptr r1t, poly_ptr r0t,
    const uint8_t seed[32], uint32_t dom, const lnp_tbox_params_t params)
{
  const unsigned int core = params->tbox->m1 - params->Z;
  const unsigned int d = params->tbox->ring->d;
  unsigned int i, j, variable, row, col;
  poly_ptr poly;
  spolymat_ptr A[1]={R2t}; spolyvec_ptr b[1]={r1t}; poly_ptr c[1]={r0t};
  spolymat_set_empty (R2t); spolyvec_set_empty (r1t); poly_set_zero (r0t);
  for (i=0; i<params->nbin; i++)
    {
      if (_iwmc_bin_core[i] < 0 && _iwmc_bin_message[i] < 0) continue;
      variable = _iwmc_bin_core[i] >= 0 ? (unsigned int)_iwmc_bin_core[i]
                   : core + params->Z + (unsigned int)_iwmc_bin_message[i];
      if (getenv("IWMC_SELECTOR_TRACE"))
        fprintf(stderr, "SELBIN i=%u var=%u\n", i, variable);
      _diag (&row,&col,2*variable+1,2*variable);
      poly=spolymat_insert_elem(R2t,row,col); poly_set_zero(poly);
      int_set_one(poly_get_coeff(poly,0));
      poly=spolyvec_insert_elem(r1t,2*variable+1); poly_set_zero(poly);
      for (j=0; j<d; j++) int_set_i64(poly_get_coeff(poly,j),-1);
    }
  spolymat_sort(R2t); spolyvec_sort(r1t);
  __schwartz_zippel_accumulate2(R2i,r1i,r0i,R2i2,r1i2,r0i2,A,b,c,1,seed,dom,params->quad_eval);
}

static void
_iwmc_selector_norm_equations (
    spolymat_ptr R2i[], spolyvec_ptr r1i[], poly_ptr r0i[],
    spolymat_ptr R2i2[], spolyvec_ptr r1i2[], poly_ptr r0i2[],
    spolymat_ptr R2t, spolyvec_ptr r1t, poly_ptr r0t,
    const uint8_t seed[32], uint32_t dom, const lnp_tbox_params_t params)
{
  const unsigned int core=params->tbox->m1-params->Z;
  unsigned int i,j,variable,row,col;
  poly_ptr poly;
  spolymat_ptr A[1]={R2t}; spolyvec_ptr b[1]={r1t}; poly_ptr c[1]={r0t};
  for (i=0; i<params->Z; i++)
    {
      spolymat_set_empty(R2t); spolyvec_set_empty(r1t); poly_set_zero(r0t);
      int_neg(poly_get_coeff(r0t,0),params->l2Bsqr[i]);
      for (j=0; j<params->n[i]; j++)
        {
          variable=_iwmc_norm_starts[i]+j;
          if (getenv("IWMC_SELECTOR_TRACE"))
            fprintf(stderr, "SELL2 blk=%u j=%u var=%u\n", i, j, variable);
          _diag(&row,&col,2*variable+1,2*variable);
          poly=spolymat_insert_elem(R2t,row,col); poly_set_zero(poly);
          int_set_one(poly_get_coeff(poly,0));
        }
      poly=spolyvec_insert_elem(r1t,2*(core+i));
      if (getenv("IWMC_SELECTOR_TRACE"))
        fprintf(stderr, "SELL2 slack blk=%u var=%u\n", i, core+i);
      int_binexp(NULL,poly,params->l2Bsqr[i]); poly_auto_self(poly);
      spolymat_sort(R2t); spolyvec_sort(r1t);
      __schwartz_zippel_accumulate2(R2i,r1i,r0i,R2i2,r1i2,r0i2,A,b,c,1,seed,dom+i,params->quad_eval);
    }
}
