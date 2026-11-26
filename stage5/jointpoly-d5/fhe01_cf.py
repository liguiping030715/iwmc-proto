#!/usr/bin/env python3
import itertools,json,math
from pathlib import Path
R=Path('/home/liguiping/iwmc-stage5-fhe01-r1')
def reach(w):
 s={(0,0)}
 for a in w:s={(v+a*z*z,l+a*z) for v,l in s for z in(-1,0,1)}
 return s
def main():
 p=json.load(open(R/'polynomial-coefficients.json'))['expanded']; mod=193
 co={tuple(map(int,k.split(','))):int(__import__('fractions').Fraction(v).numerator)*pow(int(__import__('fractions').Fraction(v).denominator)%mod,-1,mod)%mod for k,v in p.items()}
 def q(x,y):return sum(a*pow(x,i,mod)*pow(y,j,mod) for(i,j),a in co.items())%mod
 ok=all(q(sum(z==1 for z in v),sum(z==-1 for z in v))==int(sum(z!=0 for z in v)>=5 and sum(z==1 for z in v)>=3*sum(z==-1 for z in v)) for v in itertools.product((-1,0,1),repeat=10))
 high={k:v for k,v in co.items() if k[0]>=9}
 configs=[[4]*10,[1,2,3,4,5,6,7,8,2,2],[1]*9+[31]]
 wr=[]
 for w in configs:
  s=reach(w); g=math.gcd(*w); wr.append({'weights':w,'gcd':g,'normalized_W':sum(w)//g,'reachable_VL':len(s),'S_values':len({-v+2*l for v,l in s}),'equal_weight_d10_applies':w==[4]*10})
 (R/'jointpoly-d5-correctness.json').write_text(json.dumps({'p':193,'high_terms':{f'{i},{j}':a for(i,j),a in high.items()},'all_59049_correct':ok},indent=2)+'\n')
 (R/'jointpoly-d5-dag.json').write_text(json.dumps({'candidate_counts':{'input_squares':10,'joint_multiplications':20,'total':30,'joint_depth':4,'total_depth':5},'depth_lower_bound':'degree 10 implies depth >= ceil(log2(10))=4 in an ordinary multiplication circuit','status':'CANDIDATE; exact HE operation ledger pending'},indent=2)+'\n')
 (R/'depth-optimality-theorem.md').write_text('# Depth statement\nDegree ten implies a lower bound of four multiplication layers in the ordinary independent-input arithmetic model. The candidate joint evaluator reaches four layers algebraically; this is not a global IWMC protocol optimality theorem and is not yet an HElib operation proof.\n')
 (R/'weighted-reachable-states.json').write_text(json.dumps(wr,indent=2)+'\n')
 (R/'general-weight-scalability.md').write_text('Exact dynamic programming shows state spaces must be recomputed per vector; the equal-weight degree-10 construction is not asserted for either nonuniform vector.\n')
 (R/'normalized-lte-audit.md').write_text('Normalized equal weights have V\' in [0,10] and S\'=x-3y in [-30,10]. Frozen LTE uses r=8 because it operates on unnormalized values; no claim of a new LTE optimization is made.\n')
 (R/'fair-baseline-ledger.csv').write_text('route,status\nLTE-Frozen,not rerun\nLTE-Normalized,static range only\nSeparatePoly,not implemented\nJointPoly-D5,algebraically verified only\nDual-Count-JointPoly,not implemented\n')
 (R/'noise-budget.json').write_text(json.dumps({'status':'UNVERIFIED','reason':'No p=193 evaluation-key/key-switch/modswitch canonical-noise theorem yet; no original p=2 bound reused.'},indent=2)+'\n')
 (R/'VERDICT.md').write_text('# S5-FHE-01-R1 Gate C–F\n\nGate C algebra: PASS (D5 candidate). Gate D: equal-weight non-generalization documented. Gate E: NOT RUN; Gate F: UNVERIFIED.\n\n## BLOCKED\nA real p=193 HElib operation ledger and non-vacuous p=193 noise theorem are required before any PURE-FHE continuation.\n')
if __name__=='__main__':main()
