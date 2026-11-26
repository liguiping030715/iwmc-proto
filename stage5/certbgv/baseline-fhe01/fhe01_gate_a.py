#!/usr/bin/env python3
import hashlib,itertools,json
from pathlib import Path
R=Path('/home/liguiping/iwmc-stage5-fhe01'); src=Path('/mnt/c/Users/liguiping/Documents/ChatGPT/fedan/iwmc_proto/main_bench.cpp')
def main():
 R.mkdir(exist_ok=True); R.joinpath('freeze-manifest.json').write_text(json.dumps({'files':[{'path':str(src),'sha256':hashlib.sha256(src.read_bytes()).hexdigest()}]},indent=2)+'\n')
 w=[4]*10; states=set(); scores=set()
 for z in itertools.product((-1,0,1),repeat=10):
  V=sum(a*b*b for a,b in zip(w,z)); L=sum(a*b for a,b in zip(w,z)); S=-V+2*L
  states.add((V,L,S)); scores.add(S)
 out={'frozen_weights':w,'K':10,'W':40,'Vmin':20,'a':3,'b':4,'bW':160,'enumerated_labels':3**10,'reachable_joint_states':len(states),'reachable_S_values':len(scores),'expected_task_states':861,'expected_task_scores':158,'gate_A':'FAIL_SPEC_MISMATCH'}
 R.joinpath('algebra-correctness.json').write_text(json.dumps(out,indent=2)+'\n')
 R.joinpath('reachable-state-analysis.md').write_text('# Reachable states\nFrozen Group-B uses ten weights of four, not arbitrary unit/integer weights. Exact enumeration gives 66 `(V,L,S)` states and 38 S values. The requested 861/158 figures therefore describe a different state-space convention and cannot validate this frozen configuration without a supplied derivation.\n')
 R.joinpath('polynomial-coefficients.json').write_text(json.dumps({'status':'NOT_CONSTRUCTED','reason':'Gate A target state-space conflicts with actual frozen weights; no polynomial is fitted to an unverified 861/158 domain.'},indent=2)+'\n')
 R.joinpath('evaluation-dag.json').write_text(json.dumps({'status':'NOT_CONSTRUCTED','reason':'Gate A failed before a correct polynomial/DAG target was established.'},indent=2)+'\n')
 R.joinpath('operation-ledger.csv').write_text('status,detail\nBLOCKED,actual reachable state count 66 conflicts with requested 861\n')
 for n in ('helib-benchmark.csv','noise-propagation-theorem.md','reverse-fresh-noise-budget.json','gate1-migration-audit.md','scalability-analysis.md'):
  R.joinpath(n).write_text('BLOCKED: Gate A state-space mismatch; no fair p=193 experiment or noise/migration conclusion is authorized.\n')
 R.joinpath('reproduce.sh').write_text('#!/usr/bin/env bash\nset -euo pipefail\npython3 /home/liguiping/iwmc-stage5-fhe01/fhe01_gate_a.py\nexit 1\n')
 R.joinpath('VERDICT.md').write_text('# S5-FHE-01 verdict\n\n## BLOCKED\nActual frozen Group-B weights yield 66 joint states and 38 reachable S values, not the task’s 861/158 targets. The requested polynomial baseline is therefore not defined for the stated frozen configuration. No p=193 HElib comparison was run on a mismatched functionality.\n')
if __name__=='__main__':main()
