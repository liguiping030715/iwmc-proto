#!/usr/bin/env python3
"""Independent oracle: no imports from exact-degree-verifier."""
import itertools,json
from pathlib import Path
R=Path(__file__).resolve().parent;P=193
weights=(5,5,5,1,1,1,1,1,1,1)
def dec(z):
 x=sum(w for w,v in zip(weights,z) if v==1);y=sum(w for w,v in zip(weights,z) if v==-1)
 return int(x+y>=11 and x>=3*y)
truth=[dec(z) for z in itertools.product((-1,0,1),repeat=10)]
assert len(truth)==59049
# direct all-quadratic coefficient using exact Lagrange functionals
u=pow(2,P-2,P);q=0
for z,v in zip(itertools.product((-1,0,1),repeat=10),truth):
 q=(q+v*((-1)**z.count(0))*pow(u,sum(t!=0 for t in z),P))%P
assert q==176
(R/"independent-oracle.json").write_text(json.dumps({"raw_inputs":len(truth),"accepting_inputs":sum(truth),"top_coefficient":q,"method":"independent direct ternary enumeration"},indent=2)+"\n")
print("independent oracle: PASS",sum(truth),q)
