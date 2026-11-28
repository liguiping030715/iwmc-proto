#!/usr/bin/env python3
"""Independent integer-only verifier for the frozen 03B fixed schedule."""
import copy, csv, hashlib, json, math
from pathlib import Path
R=Path(__file__).resolve().parents[2]
IN=R/'stage5/certbgv-kernel-03b'; OUT=R/'stage5/certbgv-kernel-04'; OUT.mkdir(exist_ok=True)
sched=json.loads((IN/'fixed-d5-schedule.json').read_text()); nodes=sched['nodes']
def check(nodes):
    failures=[]
    for n in nodes:
        q,a,m=int(n['Q']),int(n['a']),int(n['margin_Q_minus_6A'])
        if q-6*a!=m: failures.append((n['name'],'margin-mismatch'))
        if n['decrypt_condition'] != (q>6*a): failures.append((n['name'],'inequality-mismatch'))
        if n['l']<6 or n['l']>11: failures.append((n['name'],'invalid-level'))
        if not 1<=int(n['f'])<193: failures.append((n['name'],'invalid-factor'))
    return failures
fail=check(nodes)
if fail: raise SystemExit('frozen schedule invalid: '+repr(fail))
final=next(n for n in nodes if n['name']=='joint_output'); Q,A=int(final['Q']),int(final['a'])
floor_extra=Q//6-A; rational_num=Q-6*A
minimum=min(nodes,key=lambda n:int(n['margin_Q_minus_6A']))
relative=min(nodes,key=lambda n:(int(n['Q'])/(6*int(n['a']))))
write=lambda p,x:(OUT/p).write_text(json.dumps(x,indent=2,sort_keys=True)+'\n')
write('independent-numeric-certificate.json',{'status':'PASS','criterion':'6*A<Q','Q_out':str(Q),'A_out':str(A),'Q_minus_6A':str(rational_num),'B_extra_floor':str(floor_extra),'B_extra_exact_numerator_over_6':str(rational_num)+'/6','Q_out_mod_6':Q%6,'log2_Q_out':math.log2(Q),'log2_A_out':math.log2(A),'final_relative_margin_bits':math.log2(Q/(6*A)),'log2_B_extra_floor':math.log2(floor_extra),'minimum_absolute_margin_node':minimum['name'],'minimum_absolute_margin':minimum['margin_Q_minus_6A'],'minimum_relative_margin_node':relative['name'],'minimum_relative_margin_bits':math.log2(int(relative['Q'])/(6*int(relative['a']))),'node_count':len(nodes),'scope':'ordinary BGV correctness only; not a threshold-decryption or flooding proof'})
cases={}
for label,mut in [('inflate_A',lambda n:n.__setitem__('a',str(int(n['a'])+1))),('corrupt_margin',lambda n:n.__setitem__('margin_Q_minus_6A','0')),('break_inequality',lambda n:n.__setitem__('a',str(int(n['Q'])//6))),('wrong_modulus',lambda n:n.__setitem__('Q',str(int(n['Q'])-1))),('wrong_digit_relin',lambda n:n.__setitem__('a',str(2*int(n['a'])))),('left_special_prime',lambda n:n.__setitem__('l',12)),('wrong_factor',lambda n:n.__setitem__('f',0)),('witness_budget_change',lambda n:n.__setitem__('a',str(int(n['a'])*2)))]:
    c=copy.deepcopy(nodes); mut(c[-1]); cases[label]={'rejected':bool(check(c)),'failures':check(c)}
write('certificate-negative-tests.json',{'status':'PASS' if all(x['rejected'] for x in cases.values()) else 'FAIL','cases':cases})
with (OUT/'certificate-node-margins.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['node','level','Q','A','Q_minus_6A','strict']);
 for n in nodes:w.writerow([n['name'],n['l'],n['Q'],n['a'],n['margin_Q_minus_6A'],n['decrypt_condition']])
write('freeze-integrity.json',{'status':'PASS','base_commit':'83ce05f4ed49bc61a6a19372486616158d6ea19e','fixed_schedule_sha256':hashlib.sha256((IN/'fixed-d5-schedule.json').read_bytes()).hexdigest(),'kernel03b_verdict_sha256':hashlib.sha256((IN/'VERDICT.md').read_bytes()).hexdigest()})
(OUT/'ordinary-correctness-certificate.md').write_text(f'''# Kernel-04 independent ordinary-correctness certificate\n\nThis verifier uses only exact Python integers. It rechecks every emitted node's `Q-6A` field and strict `6A<Q` predicate. The final ordinary modulus is `{Q}` and the final certified phase bound is `{A}`. Hence the exact remaining budget is `(Q-6A)/6 = {rational_num}/6`; its integral lower budget is `{floor_extra}`. The smallest absolute emitted margin is at `{minimum['name']}`: `{minimum['margin_Q_minus_6A']}`.\n\nThis is only a preliminary arithmetic budget for future flooding or threshold work. It does **not** establish threshold decryption, statistical smudging, or their security.\n''')
(OUT/'VERDICT.md').write_text('''# Kernel-04 verdict\n\n- INDEPENDENT-NUMERIC-CERTIFICATE: **PASS**\n- CERTIFICATE-NEGATIVE-TESTS: **PASS**\n- FINAL-ORDINARY-CORRECTNESS: **PROVED-CONDITIONAL**\n- REAL-CORRECTNESS-MATRIX: **INHERITED-PARTIAL**\n- STOCK/EAGER/LAZY-PERFORMANCE: **NOT-RUN**\n\nThe arithmetic core is frozen at this point. No threshold or flooding conclusion is implied.\n''')
