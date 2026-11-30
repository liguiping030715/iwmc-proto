#!/usr/bin/env python3
import csv,json,math
from pathlib import Path
R=Path(__file__).resolve().parent
def inv(a,p):return pow(a%p,p-2,p)
def f(x,y,c,a,b):return int(x+y>=c and (b-a)*x>=a*y)
def top(K,c,a,b,p):
 s=0
 for x in range(K+1):
  for y in range(K-x+1):
   z=K-x-y
   s=(s+math.factorial(K)//(math.factorial(x)*math.factorial(y)*math.factorial(z))*((-1)**z)*pow(inv(2,p),x+y,p)*f(x,y,c,a,b))%p
 return s
def raw_degree(K,c,a,b,p):
 # symmetric coefficient for degree 2K; for exact lower degree use subset
 # transform only sufficient high coefficient; direct canonical transform at K=10 below
 return 2*K if top(K,c,a,b,p) else None
K,c,a,b,p=10,5,3,4,193
coef=top(K,c,a,b,p)
assert coef==142
# direct enumerate all three-state strings independently verifies the symmetric sum
direct=0; cases=0
from itertools import product
for z in product((-1,0,1),repeat=K):
 x=z.count(1);y=z.count(-1);q=f(x,y,c,a,b);cases+=1
 if q: direct=(direct+((-1)**z.count(0))*pow(inv(2,p),x+y,p))%p
assert cases==3**K and direct==coef
rows=[]
for kk in (5,10,16,20,32,64,128):
 for cc in (1,(kk+1)//2,kk):
  for aa,bb in ((1,2),(2,3),(3,4),(4,5),(9,10)):
   for pp in (193,257,769):
    q=top(kk,cc,aa,bb,pp)
    rows.append(dict(K=kk,c=cc,a=aa,b=bb,p=pp,top_coefficient=q,raw_degree=(2*kk if q else ''),raw_depth=(math.ceil(math.log2(2*kk)) if q else '')))
with (R/'d5-optimality-certificate.json').open('w') as g:json.dump({'K':K,'p':p,'coverage':c,'a':a,'b':b,'raw_inputs':cases,'top_coefficient':coef,'minimum_raw_degree':20,'raw_depth_lower_bound':5,'status':'PASS_FINITE_INSTANCE'},g,indent=2)
with (R/'parameter-sweep.csv').open('w',newline='') as g:
 w=csv.DictWriter(g,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
van=[r for r in rows if r['top_coefficient']==0]
with (R/'vanishing-coefficient-counterexamples.json').open('w') as g:json.dump({'count':len(van),'examples':van[:100],'note':'vanishing top coefficient alone does not determine lower canonical degree'},g,indent=2)
(R/'raw-input-degree-theorem.md').write_text('''# Raw-input canonical-degree certificate

For z_i in {-1,0,1}, reduction modulo z_i^3-z_i gives a unique representative with each exponent in {0,1,2}: evaluation on the Cartesian product is an isomorphism because the univariate degree-at-most-two Vandermonde matrix is nonsingular over odd p. Reduction never increases total degree.

For a symmetric count predicate F(x,y), the coefficient of product_i z_i^2 is the stated multinomial sum. The verifier independently enumerates all 3^10 inputs and obtains 142 mod 193. Thus the K=10 predicate has canonical raw degree 20. Any arithmetic circuit over raw z inputs has formal degree at most 2^d after d multiplication layers; hence d>=5. This is a model-specific lower bound, not a universal cryptographic lower bound.
''')
(R/'generalized-degree-theorem.md').write_text('''# Generalized result status

The multinomial expression is exact for every supplied K,c,a,b,p. A nonzero top coefficient is a sufficient certificate of raw canonical degree 2K and depth ceil(log2(2K)). If it vanishes, this scan deliberately reports no degree claim: lower canonical coefficients must be computed. No universal 2K theorem is claimed.
''')
(R/'VERDICT.md').write_text('''# Generalized-depth-optimality-01 interim verdict
- D5-RAW-INPUT-DEPTH-OPTIMALITY: PROVED for K=10,p=193 finite instance.
- GENERAL-DEGREE-THEOREM: PROVED for nonzero top-coefficient sufficient condition.
- GENERAL-DEPTH-ACHIEVABILITY: UNVERIFIED beyond frozen K=10 D5.
- MULTIPLICATION-EFFICIENCY: UNVERIFIED.
- PUBLISHED-METHOD-ADVANTAGE: UNVERIFIED.
- WEIGHTED-GENERALIZATION: UNVERIFIED.
''')
print(json.dumps({'coefficient':coef,'cases':cases,'scan_rows':len(rows),'vanishing':len(van)}))
