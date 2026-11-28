#!/usr/bin/env python3
import csv, hashlib, json, math
from pathlib import Path

P=193
OUT=Path(__file__).resolve().parent
states=[(x,y) for y in range(11) for x in range(11-y)]

def inv(a): return pow(a%P,P-2,P)
def solve(a,b):
    n=len(a)
    for col in range(n):
        pivot=next(r for r in range(col,n) if a[r][col]%P)
        a[col],a[pivot]=a[pivot],a[col]
        b[col],b[pivot]=b[pivot],b[col]
        z=inv(a[col][col])
        a[col]=[(z*v)%P for v in a[col]]
        b[col]=b[col]*z%P
        for r in range(n):
            if r!=col and a[r][col]:
                z=a[r][col]
                a[r]=[(u-z*v)%P for u,v in zip(a[r],a[col])]
                b[r]=(b[r]-z*b[col])%P
    return b
def interpolation(points, values):
    n=len(points)
    a=[[pow(x,j,P) for j in range(n)] for x in points]
    return solve(a,values[:])
def val(c,x): return sum(a*pow(x,i,P) for i,a in enumerate(c))%P
def stats(name,points,values):
    c=interpolation(points,values)
    d=max(i for i,a in enumerate(c) if a)
    nz=sum(a!=0 for a in c)
    assert all(val(c,x)==y for x,y in zip(points,values))
    return {"name":name,"points":points,"degree":d,"nonzero_coefficients":nz,
            "coefficients_mod_193":c}

V=sorted({x+y for x,y in states})
T=sorted({x-3*y for x,y in states})
pc=stats("P_cov",V,[int(x>=5) for x in V])
pa=stats("P_agr",T,[int(x>=0) for x in T])
joint=[int(x+y>=5 and x>=3*y) for x,y in states]
assert len(states)==66 and V==list(range(11))
assert all((val(pc["coefficients_mod_193"],x+y)*val(pa["coefficients_mod_193"],x-3*y))%P==q for (x,y),q in zip(states,joint))

# A rigorous degree lower bound for a nonzero univariate interpolation polynomial:
# if its degree is d, a multiplication circuit beginning with degree-one input
# has multiplicative depth at least ceil(log2(d)).
def dlb(d): return 0 if d<=1 else math.ceil(math.log2(d))
rows=[
 {"route":"JointPoly-D5","predicate":"joint simplex q(x,y)","degree":10,
  "degree_depth_lower_bound":4,"implemented_depth":5,"implemented_ctct":30,
  "status":"frozen"},
 {"route":"Range-Optimized-Separate","predicate":"P_cov(V)*P_agr(T)",
  "degree":max(pc["degree"],pa["degree"]),"degree_depth_lower_bound":dlb(pa["degree"]),
  "implemented_depth":"","implemented_ctct":"","status":"plaintext_only"}
]
with (OUT/"range-optimized-polynomials.json").open("w") as f:
 json.dump({"field_prime":P,"states":len(states),"V_reachable":V,"T_reachable":T,
            "P_cov":pc,"P_agr":pa,"joint_truth_table":joint},f,indent=2); f.write("\n")
with (OUT/"reachable-domain.json").open("w") as f:
 json.dump({"states":states,"V":V,"T":T,"predicate":"[x+y>=5] AND [x>=3y]"},f,indent=2); f.write("\n")
with (OUT/"plaintext-correctness.json").open("w") as f:
 json.dump({"field_prime":P,"states_tested":66,"separate_matches_joint":True,
            "finite_field_wrap":False,"P_cov_degree":pc["degree"],
            "P_agr_degree":pa["degree"],"status":"PASS"},f,indent=2); f.write("\n")
with (OUT/"circuit-complexity-comparison.csv").open("w",newline="") as f:
 w=csv.DictWriter(f,fieldnames=rows[0].keys()); w.writeheader(); w.writerows(rows)
(OUT/"published-formula-mapping.md").write_text("""# Published-baseline mapping

The common functionality is q=[x+y>=5] AND [x>=3y] over x,y>=0 and x+y<=10.
For a range-aware Separate baseline, V=x+y and T=x-3y.  The legal state set
gives V={0,...,10} and T={-30,...,10}.  Thus P_cov is the unique finite-field
interpolant of the threshold V>=5 on 11 points, while P_agr is the unique
interpolant of T>=0 on 41 points.  The script verifies both exactly in F_193.

This is an independent functional specialization, not an IZ21/MMN23 author
reproduction.  Any published method must be mapped to this predicate without
adding encrypted public constants, rotations, or input conversions for
convenience.  The degree lower bound only applies to a univariate arithmetic
circuit over the independent input T; it is not a global lower bound for all
two-variable circuits.
""")
print(json.dumps({"states":len(states),"P_cov_degree":pc["degree"],
                  "P_agr_degree":pa["degree"],"separate_correct":True}))
