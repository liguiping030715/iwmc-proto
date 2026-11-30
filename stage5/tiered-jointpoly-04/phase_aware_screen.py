#!/usr/bin/env python3
"""Finite, fail-closed phase-aware screen for Tiered JointPoly candidates.

This script separates exact facts from pre-screen proxies.  Only D5-39 has a
complete fixed-API execution DAG and is eligible for a universal certificate.
The other representations are verified as field functions, but are *not*
promoted to a HE/noise claim until an explicit fixed-operation DAG exists.
"""
import csv, itertools, json, math
from pathlib import Path

P=193; R=Path(__file__).resolve().parent; OLD=R.parent/'tiered-jointpoly-03'
def st(k): return [(x,y) for x in range(k+1) for y in range(k+1-x)]
S1,S2=st(3),st(7)
def F(a,b,c,d): return int(5*(a+b)+c+d>=11 and 5*a+c>=3*(5*b+d))
M=[[F(a,b,c,d) for c,d in S2] for a,b in S1]

def rref(A):
 A=[row[:] for row in A]; r=0; piv=[]
 for col in range(len(A[0])):
  p=next((i for i in range(r,len(A)) if A[i][col]%P),None)
  if p is None: continue
  A[r],A[p]=A[p],A[r]; z=pow(A[r][col],P-2,P)
  A[r]=[z*v%P for v in A[r]]
  for i in range(len(A)):
   if i!=r:
    z=A[i][col]; A[i]=[(v-z*w)%P for v,w in zip(A[i],A[r])]
  piv.append(col); r+=1
 return r,piv,A
rank,pc,_=rref(M); assert rank==4
basis=[]
for row in M:
 if rref(basis+[row])[0]>len(basis): basis.append(row)
 if len(basis)==rank: break
_,cols,_=rref(basis)
def solve(row):
 aug=[[basis[j][col] for j in range(rank)]+[row[col]] for col in cols]
 for i in range(rank):
  p=next(k for k in range(i,rank) if aug[k][i]%P); aug[i],aug[p]=aug[p],aug[i]
  inv=pow(aug[i][i],P-2,P); aug[i]=[v*inv%P for v in aug[i]]
  for k in range(rank):
   if k!=i:
    z=aug[k][i]; aug[k]=[(v-z*w)%P for v,w in zip(aug[k],aug[i])]
 return [aug[i][-1] for i in range(rank)]
A=[solve(row) for row in M]; B=basis
assert all(sum(A[i][r]*B[r][j] for r in range(rank))%P==M[i][j] for i in range(10) for j in range(36))
def cen(x): x%=P; return x if x<=96 else x-P
def l1(v):return sum(abs(cen(x)) for x in v)

# Monomial / Newton support proxies are public coefficient measures, not phase
# bounds.  They are used only to choose whether a candidate merits a real DAG.
def newton(values,k):
 out=[]
 for i in range(k+1):
  for j in range(k+1-i):
   t=0
   for u in range(i+1):
    for v in range(j+1):
     idx=u*(2*k-u+3)//2+v
     t+=(-1)**(i-u+j-v)*math.comb(i,u)*math.comb(j,v)*values[idx]
   out.append(t%P)
 return out
u=[newton([A[i][r] for i in range(10)],3) for r in range(rank)]
v=[newton(B[r],7) for r in range(rank)]
assert all(sum(A[i][r]*B[r][j] for r in range(rank))%P==M[i][j] for i in range(10) for j in range(36))

ec=json.loads((OLD/'eager-universal-certificate.json').read_text())
lc=json.loads((OLD/'lazy-universal-certificate.json').read_text())
ea=int(ec['A_out']); la=int(lc['A_out']); Q=int(ec['Q_out'])
# The final Lazy alignment has public worst-case multiplier 96.  Its removal
# is a hypothetical interface audit only; component/factor correctness must be
# proven before it can be executed.
assert la%96==0
rows=[
 {'candidate':'D5-39-fixed-eager','kind':'frozen executable DAG','mul':39,'depth':5,'rank':4,'function_check':'PASS(360)','phase_mode':'exact fixed-API','terminal_A':ea,'terminal_margin':Q-6*ea,'status':'VACUOUS'},
 {'candidate':'D5-39-fixed-lazy','kind':'frozen executable DAG','mul':39,'depth':5,'rank':4,'function_check':'PASS(360)','phase_mode':'exact fixed-API','terminal_A':la,'terminal_margin':Q-6*la,'status':'VACUOUS'},
 {'candidate':'D5-39-lazy-no-final-align','kind':'output-factor hypothesis','mul':39,'depth':5,'rank':4,'function_check':'inherits only','phase_mode':'exact arithmetic lower variant','terminal_A':la//96,'terminal_margin':Q-6*(la//96),'status':'VACUOUS; interface not yet legal'},
 {'candidate':'Direct-monomial-reference','kind':'52-multiplication reference','mul':52,'depth':5,'rank':'n/a','function_check':'NOT-CONSTRUCTED-HERE','phase_mode':'no fixed DAG','terminal_A':'','terminal_margin':'','status':'NOT-CERTIFIABLE'},
 {'candidate':'Conditional-row-dedup','kind':'10 row conditions','mul':'unfixed','depth':'unfixed','rank':4,'function_check':'PASS(360 matrix)','phase_mode':'no fixed DAG','terminal_A':'','terminal_margin':'','status':'NOT-CERTIFIABLE'},
 {'candidate':'Newton-rank-basis','kind':'rank-4 Newton factors','mul':'unfixed','depth':'unfixed','rank':4,'function_check':'PASS(360 matrix)','phase_mode':'coefficient pre-screen','terminal_A':'','terminal_margin':'','status':'NOT-CERTIFIABLE'},
]
# Exhaust exactly 256 diagonal/permutation bases.  Each is an invertible
# transformation of the same M=A B^T and its function check is algebraic.
scales=(1,2,3,4)
variants=[]
for perm in itertools.permutations(range(4)):
 for diag in itertools.product(scales,repeat=4):
  if len(variants)==256:break
  # A'_{i,r}=A_{i,perm[r]}d_r; B'_{r,j}=d_r^-1B_{perm[r],j}
  aa=[[A[i][perm[r]]*diag[r]%P for r in range(4)] for i in range(10)]
  bb=[[pow(diag[r],P-2,P)*B[perm[r]][j]%P for j in range(36)] for r in range(4)]
  ok=all(sum(aa[i][r]*bb[r][j] for r in range(4))%P==M[i][j] for i in range(10) for j in range(36))
  # Coefficient proxy uses independently interpolated Newton supports.
  pu=sum(l1(newton([aa[i][r] for i in range(10)],3)) for r in range(4))
  pv=sum(l1(newton(bb[r],7)) for r in range(4))
  variants.append({'perm':perm,'diag':diag,'functional_360':ok,'tier1_proxy_l1':pu,'tier2_proxy_l1':pv,'product_proxy':pu*pv})
 if len(variants)==256:break
best=min(variants,key=lambda x:x['product_proxy'])
rows.append({'candidate':'rank-basis-transform-best-of-256','kind':'permutation/diagonal invertible basis','mul':'unfixed','depth':'unfixed','rank':4,'function_check':'PASS(360)','phase_mode':'coefficient pre-screen only','terminal_A':'','terminal_margin':'','status':'NOT-CERTIFIABLE'})
with (R/'phase-aware-search-results.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
out={'p':P,'state_shape':[10,36],'rank':rank,'all_360_function_check':True,
     'frozen_terminal':{'Q':Q,'eager_A':ea,'lazy_A':la,'lazy_no_final_align_A':la//96,
                        'max_recovered_bits':math.log2(96)},
     'basis_search':{'count':len(variants),'all_exact_functional':all(x['functional_360'] for x in variants),'best_proxy':best,
                     'warning':'coefficient proxies are not canonical-norm or universal phase certificates'},
     'candidates':rows}
(R/'candidate-circuits.json').write_text(json.dumps(out,indent=2)+'\n')
report=f'''# Phase-aware circuit analysis

## Terminal factor interface

The frozen Lazy carrier has `A={la}`.  Its final `factorAlignFixed(1)` is
charged by the public maximum centred multiplier 96.  Omitting only that
charge gives `A={la//96}` and improves the relative terminal bound by exactly
`log2(96)={math.log2(96):.12f}` bits.  This remains vacuous: its exact margin
is `{Q-6*(la//96)}`.  Therefore a non-unit final `intFactor` can only be an
output-interface optimisation, never a recovery of the approximately 129-bit
gap.  It may be used only after a fixed decryption/threshold interface proves
that the retained factor is carried and inverted correctly.

## Candidate screen

All transformations preserve `M=A B^T` exactly on the 10×36 tiered state
matrix.  The 256 basis transformations are an algebraic screen, not HE DAGs.
They cannot be assigned universal bounds until their tensor/relinearization,
factor-alignment and mod-down operations are made explicit.  The only two
complete fixed-API DAGs remain frozen D5-39 Eager/Lazy; both are vacuous.

The best sampled diagonal/permutation basis has coefficient proxy
`{best['product_proxy']}`, but this is deliberately not interpreted as a
canonical-norm improvement or a certificate.  Direct monomial, conditional
row and Newton constructions are retained as correctly specified candidate
representations; none is presented as a real HE implementation or performance
result in this gate.
'''
(R/'phase-aware-circuit-analysis.md').write_text(report)
print(json.dumps({'rank':rank,'variants':len(variants),'best_proxy':best['product_proxy']}))
