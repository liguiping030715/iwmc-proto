#include "lazer.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct { shake128_state_t state; } iwmc_xof;

void *iwmc_xof_create(const uint8_t seed[32], uint64_t crypt, uint64_t prime, uint64_t repetition)
{
  iwmc_xof *x=malloc(sizeof(*x));
  uint8_t domain[24];
  uint64_t values[3]={crypt,prime,repetition};
  unsigned int i,j;
  if(!x) return NULL;
  lazer_init();
  for(i=0;i<3;i++) for(j=0;j<8;j++) domain[8*i+j]=(values[i]>>(8*j))&255;
  shake128_init(x->state);
  shake128_absorb(x->state,(const uint8_t *)"IWMC-PROJECTION-ALPHA-v1",25);
  shake128_absorb(x->state,seed,32);
  shake128_absorb(x->state,domain,sizeof(domain));
  return x;
}

uint64_t iwmc_xof_next(void *opaque)
{
  iwmc_xof *x=opaque;
  uint8_t bytes[8]; uint64_t result=0; unsigned int j;
  shake128_squeeze(x->state,bytes,sizeof(bytes));
  for(j=0;j<8;j++) result|=((uint64_t)bytes[j])<<(8*j);
  return result;
}

void iwmc_xof_destroy(void *opaque)
{
  iwmc_xof *x=opaque;
  if(x) { shake128_clear(x->state); free(x); }
}
