#!/usr/bin/env python3
import itertools,json
from pathlib import Path
R=Path(__file__).resolve().parent;w=[5,5,5]+[1]*7
def f(z):
 x=sum(a for a,b in zip(w,z) if b==1);y=sum(a for a,b in zip(w,z) if b==-1)
 return int(x+y>=11 and x>=3*y)
hit=[False]*10
for z in itertools.product((-1,0,1),repeat=10):
 for i in range(10):
  for v in (-1,0,1):
   q=list(z);q[i]=v
   if f(z)!=f(tuple(q)):hit[i]=True
(R/"influence-analysis.json").write_text(json.dumps({"effective_institutions":sum(hit),"per_institution":hit},indent=2)+"\n")
assert all(hit);print("influence PASS")
