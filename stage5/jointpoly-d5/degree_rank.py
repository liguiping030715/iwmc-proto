#!/usr/bin/env python3
import json
from pathlib import Path
R=Path('/home/liguiping/iwmc-stage5-fhe01-r1');P=193
def states(w):
 s={(0,0)}
 for a in w:s={(v+a*z*z,l+a*z) for v,l in s for z in(-1,0,1)}
 return sorted(s)
def insert(basis, vec):
 # Incremental column-space Gaussian elimination modulo P.  Each basis entry
 # is keyed by its leading state-row, so degree d only adds the d+1 newly
 # introduced monomial columns rather than recomputing old matrices.
 v=vec[:]
 for pivot in sorted(basis):
  if v[pivot]:
   c=v[pivot]; b=basis[pivot]
   v=[(x-c*y)%P for x,y in zip(v,b)]
 pivot=next((i for i,x in enumerate(v) if x),None)
 if pivot is None:return False
 inv=pow(v[pivot],-1,P);basis[pivot]=[(x*inv)%P for x in v]
 return True
def main():
 cfg={'equal':[4]*10,'general':[1,2,3,4,5,6,7,8,2,2],'skew':[1]*9+[31]};out={}
 for n,w in cfg.items():
  S=states(w); f=[int(v>=20 and -v+2*l>=0) for v,l in S]; rows=[];mind=None; ba={};bb={};insert(bb,f)
  for d in range(41):
   for i in range(d+1):
    j=d-i;col=[pow(v,i,P)*pow(l,j,P)%P for v,l in S];insert(ba,col);insert(bb,col)
   r=len(ba);ra=len(bb);rows.append({'degree':d,'rank':r,'augmented_rank':ra,'fits':r==ra})
   if mind is None and r==ra:mind=d
  out[n]={'weights':w,'states':len(S),'minimum_degree':mind,'ranks':rows}
 R.joinpath('weighted-minimum-degree.json').write_text(json.dumps(out,indent=2)+'\n')
if __name__=='__main__':main()
