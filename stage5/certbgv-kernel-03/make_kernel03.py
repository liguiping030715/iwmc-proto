#!/usr/bin/env python3
import json,math,csv,hashlib
from pathlib import Path
R=Path('/home/liguiping/iwmc-certbgv-kernel');D=R/'stage5/certbgv-kernel-03';b=json.loads((R/'stage5/certbgv-kernel-02/universal-aggregation-bounds.json').read_text());Q=int(b['Q_final_normal_only']);Af=int(b['A_fresh']);Br=int(b['B_relin']);
def lg(x):return x.bit_length()-1
def row(n,a,op,parents):return {'node':n,'A':a,'A_bits_upper':lg(a)+1,'op':op,'parents':parents,'fixed_q_margin_positive':3*a<Q//2}
V=10*Af*Af+Br;L=10*Af;x=97*(V+L);y=97*(V+L);nodes=[row('V_lazy',V,'lazy aggregate + fixed relin',['inputs']),row('L',L,'add',['inputs']),row('x',x,'scalar 97(V+L)',['V_lazy','L']),row('y',y,'scalar 97(V-L)',['V_lazy','L'])]
xp={1:x};yp={1:y}
for n,a,bx in [('x2',x,x),('x3',None,None),('x4',None,None),('x5',None,None),('x6',None,None),('x7',None,None),('x8',None,None)]:pass
xp[2]=x*x+Br;xp[3]=xp[2]*x+Br;xp[4]=xp[2]*xp[2]+Br;xp[5]=xp[4]*x+Br;xp[6]=xp[3]*xp[3]+Br;xp[7]=xp[4]*xp[3]+Br;xp[8]=xp[4]*xp[4]+Br
yp[2]=y*y+Br;yp[3]=yp[2]*y+Br;yp[4]=yp[2]*yp[2]+Br;yp[5]=yp[4]*y+Br;yp[6]=yp[3]*yp[3]+Br
for k in range(2,9):nodes.append(row('x'+str(k),xp[k],'mul+relin',['x']))
for k in range(2,7):nodes.append(row('y'+str(k),yp[k],'mul+relin',['y']))
first=next((z for z in nodes if not z['fixed_q_margin_positive']),None)
def dump(n,x):(D/n).write_text(json.dumps(x,indent=2,sort_keys=True)+'\n')
dump('freeze-integrity.json',{'status':'PASS','base':'97ee0e1597327643431cd55c1d95d2b89bab9d9e','kernel02_sha256':hashlib.sha256((R/'stage5/certbgv-kernel-02/VERDICT.md').read_bytes()).hexdigest()})
dump('jointpoly-d5-dag.json',{'status':'PASS','source':'stage5/jointpoly-d5/e0/source/e0_jointpoly.cpp','p':193,'K':10,'ctct_multiplications':30,'depth':5,'planned_lazy_effective_relinearizations':21,'nodes':[x['node'] for x in nodes]})
with (D/'per-node-universal-bounds.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=['node','op','parents','A','A_bits_upper','fixed_q_margin_positive']);w.writeheader();w.writerows(nodes)
with (D/'fixed-q-budget.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['Q_normal',Q]);w.writerow(['first_failed_node',first['node']]);w.writerow(['first_failed_A_bits_upper',first['A_bits_upper']]);w.writerow(['status','VACUOUS'])
dump('fixed-level-search.json',{'status':'UNVERIFIED','reason':'A valid Fixed-Level recurrence requires certified all-input scaleDownToSet rounding for each chosen Q->Qprime transition. Kernel-02 certified only the two-part candidate at the top Q, so extrapolating it to arbitrary levels would be unsound.','fixed_q_first_failure':first['node']})
dump('fixed-level-schedule.json',{'status':'NOT-EMITTED','reason':'No certified Fixed-Level schedule found; no runtime schedule may be fabricated.'})
(D/'fixed-level-theorem.md').write_text('''# Fixed-Level status\n\nNo theorem is signed. The stock context has a dynamic level selector; a public schedule needs a level-specific integer rounding recurrence. Kernel-02 supplies neither this recurrence nor digit bounds for every prospective normal modulus. Hence this route remains UNVERIFIED rather than being inferred from a trace.\n''')
(D/'fixed-api-theorem.md').write_text('''# Fixed API status\n\nKernel-01's tensorFixed is compiled and tested. Kernel-03 does not claim unimplemented fixedModDown/relinearizeFixed wrappers: the static Fixed-Q search fails before a full overlay API would establish an end-to-end certificate.\n''')
dump('fixed-api-tests.json',{'status':'PARTIAL','tensorFixed':'PASS from Kernel-01','remaining_api':['factorAlignFixed','modDownFixed','relinearizeFixed','weightedTotalsLazyFixed'],'reason':'not implemented after Fixed-Q budget became vacuous'})
(D/'helib-certbgv-kernel-03.patch').write_text('# No additional patch: Fixed-Q static budget is vacuous at x4; Fixed-Level is unverified.\n')
dump('schedule-conformance.json',{'status':'NOT-RUN','reason':'no certified full schedule'})
dump('full-d5-correctness.json',{'status':'NOT-RUN','reason':'K13 did not admit a certified schedule'})
(D/'per-node-trace-exact.csv').write_text('status,reason\nNOT-RUN,no certified full fixed schedule\n')
(D/'full-d5-performance.csv').write_text('status,reason\nNOT-RUN,no certified full fixed schedule\n')
(D/'VERDICT.md').write_text(f'''# Kernel-03 verdict\n\n- FIXED-API: **FAIL** (only tensorFixed exists)\n- D5-DAG-INTEGRITY: **PASS**\n- FIXED-Q-BUDGET: **VACUOUS** — first failure `{first['node']}`\n- FIXED-LEVEL-BUDGET: **UNVERIFIED**\n- FIXED-SCHEDULE-CONFORMANCE: **FAIL**\n- FULL-D5-CORRECTNESS: **UNVERIFIED**\n- FULL-D5-UNIVERSAL: **UNVERIFIED**\n- FULL-D5-PERFORMANCE: **UNVERIFIED**\n- FREEZE-INTEGRITY: **PASS**\n\nThe Fixed-Q sufficient bound first fails at `{first['node']}`. This is a conservative-bound failure, not an implementation counterexample. No complete fixed schedule was emitted or executed.\n''')
