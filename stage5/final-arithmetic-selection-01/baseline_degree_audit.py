#!/usr/bin/env python3
"""Exact finite-field audit for the frozen 5:1 weighted functionality."""
import itertools,json
from pathlib import Path
P=193; R=Path(__file__).resolve().parent
w=(5,5,5,1,1,1,1,1,1,1)
states=set()
for z in itertools.product((-1,0,1),repeat=10):
 h=sum(q*x for q,x in zip(w,z) if x>0); n=sum(q*(-x) for q,x in zip(w,z) if x<0)
 states.add((h,n))
assert len(states)==270
def f(h,n):return int(h+n>=11 and h>=3*n)
V=sorted({h+n for h,n in states}); T=sorted({h-3*n for h,n in states}); Tc=sorted({h-3*n for h,n in states if h+n>=11})
def solve(A,b):
 a=[row[:] + [q] for row,q in zip(A,b)]; r=0; cols=len(A[0])
 for c in range(cols):
  p=next((i for i in range(r,len(a)) if a[i][c]%P),None)
  if p is None:continue
  a[r],a[p]=a[p],a[r];iv=pow(a[r][c],P-2,P);a[r]=[x*iv%P for x in a[r]]
  for i in range(len(a)):
   if i!=r:
    z=a[i][c];a[i]=[(x-z*y)%P for x,y in zip(a[i],a[r])]
  r+=1
 return r, any(a[i][-1]%P for i in range(r,len(a))), a
def uni(xs,vals):
 for d in range(len(xs)):
  r,bad,m=solve([[pow(x,j,P) for j in range(d+1)] for x in xs],vals)
  if not bad and r==d+1:
   return d,[m[i][-1]%P for i in range(d+1)]
 raise RuntimeError
dc,cc=uni(V,[int(x>=11) for x in V]); da,ca=uni(T,[int(x>=0) for x in T])
def min_total():
 pts=sorted(states); y=[f(*x) for x in pts]
 for d in range(23):
  mons=[(i,j) for i in range(d+1) for j in range(d+1-i)]
  A=[[pow(h,i,P)*pow(n,j,P)%P for i,j in mons] for h,n in pts]
  rank,bad,rref=solve(A,y)
  if not bad:
   # The chosen RREF solution sets free variables to zero.  It is a
   # deterministic valid interpolant, not a claim of uniqueness at d=22.
   coeff=[0]*len(mons)
   pivots=[]
   for row in rref:
    pivot=next((j for j,x in enumerate(row[:-1]) if x%P),None)
    if pivot is not None:
     coeff[pivot]=row[-1]%P;pivots.append(pivot)
   assert all(sum(c*pow(h,i,P)*pow(n,j,P)%P for c,(i,j) in zip(coeff,mons))%P==v
              for (h,n),v in zip(pts,y))
   return d,len(mons),rank,mons,coeff
 raise RuntimeError
djoint,nmon,rank,mons,coeff=min_total()
out={'weights':list(w),'weighted_states':len(states),'V_values':V,'T_values':T,'T_coverage_values':Tc,
 'V_cardinality':len(V),'T_cardinality':len(T),'T_coverage_cardinality':len(Tc),
 'coverage_degree':dc,'coverage_top_coefficient':cc[-1],
 'agreement_degree':da,'agreement_top_coefficient':ca[-1],
 'global_joint_degree':djoint,'global_monomials':nmon,'global_rank':rank,
 'global_joint_terms':[[i,j,c] for (i,j),c in zip(mons,coeff) if c],
 'functionality':'[H+N>=11] AND [H-3N>=0]'}
assert (len(V),len(T),len(Tc),dc,da,cc[-1],ca[-1],djoint)==(23,86,86,22,85,21,176,22)
(R/'baseline-degree-audit.json').write_text(json.dumps(out,indent=2)+'\n')
print(json.dumps({k:out[k] for k in ('weighted_states','V_cardinality','T_cardinality','T_coverage_cardinality','coverage_degree','agreement_degree','global_joint_degree')}))
