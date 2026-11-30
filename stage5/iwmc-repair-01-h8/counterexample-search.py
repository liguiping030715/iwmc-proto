#!/usr/bin/env python3
"""Exhaustive toy-model audit of the *actual shape* of the H8 projection.

This is deliberately not an Aw=b surrogate: rows are alpha-inner-products of
the BGV-shaped residual pk*r + t*e.  A hit is only a projection-kernel example
in a small ring and is never represented as an attack on the frozen instance.
"""
import itertools, json
from pathlib import Path

Q, N, T = 17, 3, 2
PK = (3, 5, 7)
ALPHAS = ((1, 4, 9), (2, 7, 6))
vals = (-1, 0, 1)
def conv(a, b):
    z=[0]*N
    for i,x in enumerate(a):
        for j,y in enumerate(b): z[(i+j)%N]=(z[(i+j)%N]+x*y)%Q
    return tuple(z)
def residual(r,e): return tuple((x+T*y)%Q for x,y in zip(conv(PK,r),e))
def dot(a,b): return sum(x*y for x,y in zip(a,b))%Q
hits=[]
for r in itertools.product(vals, repeat=N):
 for e in itertools.product(vals, repeat=N):
    z=residual(r,e)
    if z != (0,)*N and all(dot(alpha,z)==0 for alpha in ALPHAS):
        hits.append({'r':r,'e':e,'residual':z,'projection':[dot(a,z) for a in ALPHAS]})
        if len(hits)==3: break
 if len(hits)==3: break
out={'model':{'ring':'Z_17[X]/(X^3-1)','n':N,'t':T,'pk':PK,
              'projection_rows':ALPHAS,'witness_coefficients':list(vals)},
     'enumerated_witnesses':3**(2*N),'hits':hits,
     'interpretation':'TOY_PROJECTION_KERNEL_ONLY; does not satisfy frozen RNS, SIMD, L2, A1, or LaZer constraints.'}
assert hits
Path(__file__).with_name('counterexample-results.json').write_text(json.dumps(out,indent=2)+'\n')
print(json.dumps({'hits':len(hits),'first':hits[0]},indent=2))
