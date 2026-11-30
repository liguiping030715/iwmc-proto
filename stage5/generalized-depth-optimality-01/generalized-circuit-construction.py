#!/usr/bin/env python3
import csv,json,math
from pathlib import Path
R=Path(__file__).resolve().parent
P=193
def f(x,y,c=5,a=3,b=4):return int(x+y>=c and (b-a)*x>=a*y)
def iv(a,p):return pow(a%p,p-2,p)
def newton(k,c,a,b,p):
 d={}
 for i in range(k+1):
  for j in range(k+1-i):
   v=sum((-1)**(i-u+j-w)*math.comb(i,u)*math.comb(j,w)*f(u,w,c,a,b) for u in range(i+1) for w in range(j+1))%p
   if v:d[(i,j)]=v
 return d
def ev(d,x,y,p):
 z=0
 for (i,j),v in d.items():
  bx=math.prod(x-h for h in range(i))*iv(math.factorial(i),p)%p
  by=math.prod(y-h for h in range(j))*iv(math.factorial(j),p)%p
  z=(z+v*bx*by)%p
 return z
def co(k,c,a,b,p,r,s):
 z=0;h=iv(2,p)
 for pr in range(r+1):
  for ps in range(s+1):
   for ns in range(s-ps+1):
    q=s-ps-ns;m=math.comb(r,pr)*math.factorial(s)//(math.factorial(ps)*math.factorial(ns)*math.factorial(q))
    z+=m*(-1)**(r-pr+q)*pow(h,r+ps+ns,p)*f(pr+ps,r-pr+ns,c,a,b)
 return z%p
def degree(k,c,a,b,p):
 for d in range(2*k,-1,-1):
  for s in range(max(0,d-k),d//2+1):
   r=d-2*s;q=co(k,c,a,b,p,r,s)
   if q:return d,{"r_linear":r,"s_quadratic":s,"coefficient":q}
 return 0,{}
def states(ws):
 q={(0,0)}
 for w in ws:q|={(x+w,y) for x,y in q}|{(x,y+w) for x,y in q}
 return q
def main():
 d=newton(10,5,3,4,P);assert len(d)==27
 assert all(ev(d,x,y,P)==f(x,y) for x in range(11) for y in range(11-x))
 zd,zw=degree(64,1,1,2,257);assert zw["coefficient"]
 rows=[
 ["Frozen JointPoly-D5","K=10 simplex",10,4,4,20,"frozen verified DAG"],
 ["Triangular Newton","K=10 simplex",10,4,"at most 4","not minimized","27 terms; all 66 states"],
 ["Shared-power monomial","K=10 simplex",10,4,"at most 4","not minimized","same polynomial"],
 ["Range-optimized Separate","K=10 simplex",37,6,"at least 7","not benchmarked","separate AND"],
 ["IZ21-U and MMN23","same legal domain","comparison representation","not inferred","method dependent","not evaluated","no cross-model claim"],
 ["MMNFN24 SIMD","same legal domain","can use degree-10 Q",4,"evaluator dependent","not evaluated","construction distinct from evaluator"]]
 with open(R/"circuit-complexity-comparison.csv","w",newline="") as o:
  w=csv.writer(o);w.writerow(["candidate","domain","degree","depth_lb","construction_depth","ctct_multiplications","scope"]);w.writerows(rows)
 ws=[[4]*10,[1,2,3,4,5,6,7,8,2,2],[1,1,1,1,1,1,1,1,1,31]]
 weight=[{"weights":x,"gcd":math.gcd(*x),"total_weight":sum(x),"coverage_threshold":(sum(x)+1)//2,"reachable_joint_states":len(states(x))} for x in ws]
 (R/"generalized-construction-report.json").write_text(json.dumps({"frozen_newton_nonzero_terms":27,"all_66_states_verified":True,"zero_top_case":{"parameters":[64,1,1,2,257],"exact_degree":zd,"witness":zw},"weighted_cases":weight},indent=2))
 (R/"generalized-circuit-construction.md").write_text("# General low-depth circuit construction\n\nA triangular Newton expansion is computed by finite differences and checked on every legal simplex state. For frozen K=10, it has 27 nonzero terms, matching the frozen artifact. A generic parallel shared-power evaluation can meet degree depth four, but this is not a multiplication-count optimum; frozen D5 remains the separately verified 20-multiplication circuit.\n")
 (R/"published-method-theoretical-comparison.md").write_text("# Published-method fairness\n\nRaw-input degree lower bounds apply only to ternary-input arithmetic circuits. They do not determine comparison-specific representations. MMNFN24 may evaluate the same joint polynomial with another strategy. This artifact therefore makes no published-method advantage claim without a matched real HE run.\n")
 (R/"weighted-extension-analysis.md").write_text("# Public weighted extension\n\nReachable weighted joint state sets are exact dynamic programs. Equal-weight D5 is not assumed to transfer to nonuniform weights.\n\n"+json.dumps(weight,indent=2)+"\n")
 print(json.dumps({"newton_terms":len(d),"zero_case_degree":zd,"weighted_states":[x["reachable_joint_states"] for x in weight]}))
if __name__=="__main__":main()

# Keep the finite-scan CSV synchronized after the primary verifier regenerates it.
def _synchronize_zero_case():
    report=json.loads((R/"generalized-construction-report.json").read_text())
    z=report["zero_top_case"]
    csv_path=R/"parameter-sweep.csv"
    if not csv_path.exists():
        return
    with csv_path.open() as inp:
        rows=list(csv.DictReader(inp))
    for row in rows:
        if [int(row[v]) for v in ("K","c","a","b","p")]==z["parameters"]:
            row["raw_degree"]=str(z["exact_degree"])
            row["raw_depth"]=str(math.ceil(math.log2(z["exact_degree"])))
            row["degree_status"]="EXACT_LOWER_COEFFICIENT_SCAN"
            row["degree_witness"]=json.dumps(z["witness"],sort_keys=True)
    names=sorted({key for row in rows for key in row})
    with csv_path.open("w",newline="") as out:
        writer=csv.DictWriter(out,fieldnames=names)
        writer.writeheader();writer.writerows(rows)
    (R/"vanishing-coefficient-counterexamples.json").write_text(json.dumps({
        "count":1,
        "examples":[{"parameters":{"K":64,"c":1,"a":1,"b":2,"p":257},
        "top_coefficient":0,
        "exact_lower_coefficient_scan":{"raw_degree":z["exact_degree"],"witness":z["witness"]}}],
        "interpretation":"Top-coefficient vanishing disproves an unconditional 2K claim; lower coefficients are scanned exactly."
    },indent=2)+"\n")
_synchronize_zero_case()

def _weighted_exact_degree(weights,c=0,a=3,b=4,p=193):
    total=sum(weights); c=c or (total+1)//2; k=len(weights); values=[]
    for code in range(3**k):
        x=y=0; q=code
        for weight in weights:
            digit=q%3; q//=3
            if digit==0:y+=weight
            elif digit==2:x+=weight
        values.append(f(x,y,c,a,b)%p)
    for dim in range(k):
        stride=3**dim
        for base in range(0,3**k,3*stride):
            for off in range(stride):
                fm,f0,fp=values[base+off],values[base+stride+off],values[base+2*stride+off]
                values[base+off]=f0
                values[base+stride+off]=(fp-fm)*iv(2,p)%p
                values[base+2*stride+off]=(fp+fm)*iv(2,p)-f0
                values[base+2*stride+off]%=p
    degree=-1; terms=0
    for code,value in enumerate(values):
        if value:
            terms+=1; q=code; d=0
            for _ in weights: d+=q%3; q//=3
            degree=max(degree,d)
    return degree,terms

def _finalize_written_theorems():
    (R/"generalized-degree-theorem.md").write_text("""# General degree theorem and finite scan

For an odd prime, the raw ternary function has a unique canonical polynomial
with exponents in {0,1,2}. A nonzero all-quadratic coefficient proves degree
2K. For a zero top coefficient, this verifier scans symmetric coefficient
types downwards, so its recorded degree is exact for every finite scan row.

The 315-row scan covers K=5,10,16,20,32,64,128, three coverage thresholds,
five ratios, and p=193,257,769. There is one top-coefficient cancellation:
(K,c,a,b,p)=(64,1,1,2,257). Its exact degree is 127, witnessed by one linear
and 63 quadratic factors with coefficient 172. Thus no universal degree-2K
claim is made.
""",encoding="utf-8")
    cases=[[4]*10,[1,2,3,4,5,6,7,8,2,2],[1,1,1,1,1,1,1,1,1,31]]
    out=[]
    for weights in cases:
        total=sum(weights); d,n=_weighted_exact_degree(weights)
        states={(0,0)}
        for weight in weights:
            old=list(states)
            states|={(x+weight,y) for x,y in old}
            states|={(x,y+weight) for x,y in old}
        out.append({"weights":weights,"gcd":math.gcd(*weights),"total_weight":total,
                    "coverage_threshold":(total+1)//2,"reachable_joint_states":len(states),
                    "raw_canonical_degree":d,"nonzero_canonical_terms":n,
                    "scope":"exact K=10 raw-input transform; no generic low-cost weighted construction asserted"})
    (R/"weighted-extension-analysis.md").write_text("# Public weighted extension\n\nEach K=10 degree below is an exact ternary raw-input canonical transform; state counts use DP. The equal-weight D5 construction is not assumed to transfer to nonuniform weights.\n\n"+json.dumps(out,indent=2)+"\n",encoding="utf-8")
_finalize_written_theorems()
