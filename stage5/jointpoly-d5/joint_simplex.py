#!/usr/bin/env python3
import itertools,json,math,hashlib
from fractions import Fraction
from pathlib import Path
R=Path('/home/liguiping/iwmc-stage5-fhe01-r1')
def f(x,y): return int(x+y>=5 and x>=3*y)
def binpoly(n):
 p={0:Fraction(1)}
 for k in range(n):
  q={}
  for d,a in p.items(): q[d+1]=q.get(d+1,0)+a; q[d]=q.get(d,0)-a*k
  p={d:a/Fraction(k+1) for d,a in q.items()}
 return p
def coeff(n):
 out={}
 for i in range(n+1):
  for j in range(n+1-i):
   v=sum((-1)**(i-a+j-b)*math.comb(i,a)*math.comb(j,b)*f(a,b) for a in range(i+1) for b in range(j+1))
   if v:out[i,j]=v
 return out
def main():
 R.mkdir(exist_ok=True)
 src=Path('/mnt/c/Users/liguiping/Documents/ChatGPT/fedan/iwmc_proto/main_bench.cpp')
 (R/'freeze-manifest.json').write_text(json.dumps({'sha256':hashlib.sha256(src.read_bytes()).hexdigest(),'path':str(src)},indent=2)+'\n')
 tri40=[(x,y) for x in range(41) for y in range(41-x)]; tri10=[(x,y) for x in range(11) for y in range(11-x)]
 c=coeff(10); mono={}
 for (i,j),a in c.items():
  for dx,vx in binpoly(i).items():
   for dy,vy in binpoly(j).items():mono[dx,dy]=mono.get((dx,dy),0)+a*vx*vy
 mono={k:v for k,v in mono.items() if v}
 ok=all(sum(a*math.comb(x,i)*math.comb(y,j) for (i,j),a in c.items())==f(x,y) for x,y in tri10)
 labels=[]
 for z in itertools.product((-1,0,1),repeat=10):
  x=sum(t==1 for t in z);y=sum(t==-1 for t in z); labels.append((x,y))
 actual=set(labels)
 payload={'equal_weight_normalized_states':len(actual),'simplex_states':len(tri10),'universal_integer_simplex_states':len(tri40),'universal_score_values':len({x-3*y for x,y in tri40}),'equal_weight_score_values':len({x-3*y for x,y in tri10}),'newton_nonzero_terms':len(c),'expanded_monomials':len(mono),'all_59049_labels_correct':ok,'task_claims':{'states':861,'scores':158,'newton':27,'monomials':49}}
 (R/'algebra-correctness.json').write_text(json.dumps(payload,indent=2)+'\n')
 (R/'polynomial-coefficients.json').write_text(json.dumps({'newton':{f'{i},{j}':a for (i,j),a in c.items()},'expanded':{f'{i},{j}':str(a) for (i,j),a in mono.items()}},indent=2)+'\n')
 (R/'state-space-correction.md').write_text(f'# State-space correction\nUniversal weighted counts have {len(tri40)} simplex states, while normalized equal weights have {len(tri10)} and exact labels realize {len(actual)}. Universal score count computed from x-3y is {payload["universal_score_values"]}, not an assumed 158.\n')
 (R/'joint-simplex-theorem.md').write_text(f'# Joint simplex interpolation\nThe displayed Newton construction interpolates f on every x,y>=0,x+y<=10 and all 59049 labels. Its independently computed sparse counts are {len(c)} Newton terms and {len(mono)} monomials. These values must govern the next DAG, rather than unverified target counts.\n')
 status='GATE_A_PASS' if ok else 'FAIL'
 (R/'VERDICT.md').write_text(f'# S5-FHE-01-R1\n\n{status}: exact function verified; coefficient counts are evidence above. Gates C–F are not started until DAG counts are derived from these coefficients.\n')
 (R/'reproduce-r1.sh').write_text('#!/usr/bin/env bash\nset -euo pipefail\npython3 /home/liguiping/iwmc-stage5-fhe01-r1/joint_simplex.py\n')
if __name__=='__main__':main()
