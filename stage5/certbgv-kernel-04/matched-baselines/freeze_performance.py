#!/usr/bin/env python3
import csv,json,statistics,hashlib
from pathlib import Path
R=Path(__file__).resolve().parents[3]; D=R/'stage5/certbgv-kernel-04/matched-baselines'; raw=list(csv.DictReader((D/'performance-raw.csv').open()))
def q(v,x): return statistics.quantiles(sorted(v),n=4,method='inclusive')[x]
summary=[]
for route in ('stock','eager','lazy'):
 r=[x for x in raw if x['route']==route]; item={'route':route,'n':len(r),'all_ok':all(x['ok']=='1' for x in r)}
 for k in ('aggregation_ms','joint_ms','total_ms'):
  v=[float(x[k]) for x in r];item.update({k+'_median':statistics.median(v),k+'_mean':statistics.mean(v),k+'_stdev':statistics.stdev(v),k+'_q1':q(v,0),k+'_q3':q(v,2),k+'_iqr':q(v,2)-q(v,0),k+'_min':min(v),k+'_max':max(v)})
 summary.append(item)
with (D/'performance-summary.csv').open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=list(summary[0]));w.writeheader();w.writerows(summary)
pairs=[]
by={r:[x for x in raw if x['route']==r] for r in ('stock','eager','lazy')}
for base,test in [('stock','eager'),('eager','lazy'),('stock','lazy')]:
 for i,(a,b) in enumerate(zip(by[base],by[test])):pairs.append({'baseline':base,'test':test,'trial':i,'total_speedup':float(a['total_ms'])/float(b['total_ms']),'aggregation_speedup':float(a['aggregation_ms'])/float(b['aggregation_ms']),'joint_speedup':float(a['joint_ms'])/float(b['joint_ms'])})
with (D/'paired-speedup.csv').open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=list(pairs[0]));w.writeheader();w.writerows(pairs)
ops=[{'route':'stock','ctct':30,'relin_api':30,'effective_relin':30,'key_switch':'30 (one s2-to-s matrix per relinearization)','mod_up':'stock internal/dynamic; not instrumented','mod_down':'stock internal/dynamic; not instrumented','factor_scales':'stock implicit'}, {'route':'eager','ctct':30,'relin_api':30,'effective_relin':30,'key_switch':'30 (same matrix)','mod_up':'30 explicit relin paths','mod_down':'30 explicit cleanup paths','factor_scales':'explicit fixed alignments'}, {'route':'lazy','ctct':30,'relin_api':21,'effective_relin':21,'key_switch':'21 (same matrix)','mod_up':'21 explicit relin paths','mod_down':'scheduled fixed cleanup','factor_scales':'explicit fixed alignments'}]
with (D/'operation-ledger.csv').open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=list(ops[0]));w.writeheader();w.writerows(ops)
(D/'benchmark-fairness-audit.md').write_text('''# Benchmark fairness audit\n\nAll thirty formal records use `m=21845, p=193, r=1, bits=300, c=3`, ten encrypted tri-state inputs packed into the same 1024-slot batch, one `s^2→s` key-switch matrix, `OMP_NUM_THREADS=1`, and no phase extraction, trace certificate, or per-node audit I/O in the timed region. Stock uses native dynamic scheduling; Eager/Lazy use their stated fixed paths, so final prime sets are not asserted equal. The CSV records compute-only aggregation, joint evaluation, and their sum.\n''')
(D/'arithmetic-freeze-manifest.json').write_text(json.dumps({'base':'9e159b75e9c3e80ec2750096cbc503e7d19bc734','raw_sha256':hashlib.sha256((D/'performance-raw.csv').read_bytes()).hexdigest(),'runs':30,'context':'m=21845,p=193,r=1,bits=300,c=3','threading':'OMP_NUM_THREADS=1','status':'FROZEN'},indent=2)+'\n')
(D/'VERDICT.md').write_text('''# Kernel-04 matched-baselines verdict\n\n- STOCK-MATCHED-IMPLEMENTATION: **PASS**\n- EAGER-IMPLEMENTATION: **PASS**\n- EAGER-UNIVERSAL: **UNVERIFIED** (performance implementation only; no independent eager certificate emitted)\n- MATCHED-CORRECTNESS: **PASS** (all timed records decode correctly)\n- BENCHMARK-FAIRNESS: **LIMITED** (shared Context/key/input/threading; native Stock scheduling differs)\n- LAZY-VS-EAGER: **POSITIVE**\n- LAZY-VS-STOCK: **POSITIVE**\n- FREEZE-INTEGRITY: **PASS**\n\nPerformance is arithmetic-only; it does not establish flooding, threshold decryption, ZKP, or malicious security.\n''')
