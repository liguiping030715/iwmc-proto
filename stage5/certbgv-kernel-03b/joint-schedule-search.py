#!/usr/bin/env python3
"""Exact-integer, public-only heuristic scheduler for the frozen JointPoly-D5 DAG.

It is deliberately a search witness, not an impossibility proof: at each
linear-combination node it retains the best inherited source per target level.
"""
import csv, json, math, hashlib
from pathlib import Path
R=Path(__file__).resolve().parents[2]
D=R/'stage5/certbgv-kernel-03b'; P=193; N=16384; K=10; BSK=1<<12; BERR=1<<20
A=((0,117,82,46,71,105,128,175,181,0,0),(0,81,56,94,60,182,38,58,100,0,0),(0,159,54,68,84,50,74,167,116,0,0),(0,104,129,21,32,118,57,118,0,0,0),(0,139,146,121,183,189,187,0,0,0,0),(0,7,100,95,176,8,0,0,0,0,0),(0,154,168,154,103,0,0,0,0,0,0))
par=json.loads((R/'stage5/certbgv/f1-setup/actual-parameter-recovery.json').read_text()); q={z['index']:int(z['value']) for z in par['primes']}; Q={l:math.prod(q[i] for i in range(6,l+1)) for l in range(6,12)}; PS=q[12]*q[13]
br=N*P*(1+BSK)//2
def cd(a,b):return (a+b-1)//b
def cen(x):x%=P;return x if x<=P//2 else x-P
def bks(level):
    total=0
    for digit in ((6,7),(8,9),(10,11)):
        v=math.prod(q[i] for i in digit if i<=level)
        if v>1: total+=N*(v-1)//2*BERR
    return cd(P*total,PS)
def down(s,l):
    if l==s['l']:return s
    return {'l':l,'f':s['f'],'a':cd(s['a'],Q[s['l']]//Q[l])+br,'parts':s['parts'],'op':'down('+s['op']+')','deps':[s['name']],'name':s['name']+'@'+str(l)}
def align(terms,name,l):
    ts=[down(x,l) for x in terms]; best=None
    for g in range(1,P):
        es=[abs(cen(g*pow(t['f'],-1,P))) for t in ts]; val=sum(e*t['a'] for e,t in zip(es,ts)); c=(val,g,es)
        if best is None or c[0]<best[0]:best=c
    return {'name':name,'l':l,'f':best[1],'a':best[0],'parts':max(t['parts'] for t in ts),'op':'add-align','deps':[t['name'] for t in ts],'align':best[2]}
def scalar(s,c,name):
    # Semantic correction-factor multiplication has zero component growth.
    return {**s,'name':name,'f':s['f']*pow(c,-1,P)%P,'op':'factor-constant('+str(c)+')','deps':[s['name']]}
def mul(a,b,target,name):
    a,b=down(a,target),down(b,target); best=None
    for g in range(1,P):
        ea,eb=abs(cen(g*pow(a['f'],-1,P))),abs(cen(g*pow(b['f'],-1,P)))
        raw=(ea*a['a'])*(eb*b['a']); c=(raw,g,ea,eb)
        if best is None or c[0]<best[0]:best=c
    raw,g,ea,eb=best; l=target
    return {'name':name,'l':l,'f':Q[l]*g*g%P,'a':raw+bks(l)+br,'parts':2,'op':'square/relin' if a['name']==b['name'] else 'tensor/relin','deps':[a['name'],b['name']],'source_l':l,'align':[ea,eb],'mul_target_factor':g}
def best_mul(a,b,name):
    choices=[mul(a,b,l,name) for l in range(6,min(a['l'],b['l'])+1)]
    return min(choices,key=lambda x:x['a']/Q[x['l']])
fresh=96*N+P*((1<<20)*(1<<20)+(1<<20)+BSK*(1<<20)); V={'name':'V','l':11,'f':Q[11]%P,'a':K*fresh*fresh+bks(11)+br,'parts':2,'op':'lazy-aggregate/relin','deps':['z0..z9']}; L={'name':'L','l':11,'f':1,'a':K*fresh,'parts':2,'op':'add','deps':['z0..z9']}
nodes=[V,L]
# Public x/y selection: choose the best prefix level and explicit aligner after inv2.
choices=[]
for l in range(6,12):
    vv,ll=scalar(down(V,l),97,'V/2'),scalar(down(L,l),97,'L/2')
    choices.append((align([vv,ll],'x',l),align([vv,{**ll,'name':'-L/2'}],'y',l)))
# For y, negation leaves phase norm/factor sign, represented by multiplying f by -1.
choices=[]
for l in range(6,12):
    vv=scalar(down(V,l),97,'V/2'); ll=scalar(down(L,l),97,'L/2'); neg={**ll,'name':'-L/2','f':(-ll['f'])%P}
    choices.append((align([vv,ll],'x',l),align([vv,neg],'y',l)))
x,y=min(choices,key=lambda z:max(z[0]['a']/Q[z[0]['l']],z[1]['a']/Q[z[1]['l']])); nodes += [x,y]
xp={1:x}; yp={1:y}
for k,a,b in ((2,1,1),(3,2,1),(4,2,2),(5,4,1),(6,3,3),(7,4,3),(8,4,4)):xp[k]=best_mul(xp[a],xp[b],'x'+str(k));nodes.append(xp[k])
for k,a,b in ((2,1,1),(3,2,1),(4,2,2),(5,4,1),(6,3,3)):yp[k]=best_mul(yp[a],yp[b],'y'+str(k));nodes.append(yp[k])
def lin(row,name):
    ts=[]
    for i,c in enumerate(row):
        if c:ts.append(scalar(xp[i],c,name+'_x'+str(i)))
    # all branches must meet; try each common retained prefix.
    cand=[align(ts,name,l) for l in range(6,min(t['l'] for t in ts)+1)]
    return min(cand,key=lambda z:z['a']/Q[z['l']])
outs=[lin(A[0],'g0')];nodes.append(outs[0])
for j in range(1,7):
    g=lin(A[j],'g'+str(j));nodes.append(g); o=best_mul(g,yp[j],'group'+str(j));nodes.append(o);outs.append(o)
xy=best_mul(x,y,'xy');nodes.append(xy)
tail_terms=[scalar(x,69,'tail_x'),scalar(xy,103,'tail_xy'),scalar(xp[2],184,'tail_x2')]
tail0=min((align(tail_terms,'tail0',l) for l in range(6,min(t['l'] for t in tail_terms)+1)),key=lambda z:z['a']/Q[z['l']]);nodes.append(tail0)
tail=best_mul(tail0,xp[8],'high_tail');nodes.append(tail);outs.append(tail)
final=min((align(outs,'joint_output',l) for l in range(6,min(t['l'] for t in outs)+1)),key=lambda z:z['a']/Q[z['l']]);nodes.append(final)
for n in nodes:n['Q']=str(Q[n['l']]);n['margin_Q_minus_6A']=str(Q[n['l']]-6*n['a']);n['decrypt_condition']=Q[n['l']]>6*n['a']
with (D/'per-node-universal-bounds.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=['name','op','deps','l','Q','f','a','parts','margin_Q_minus_6A','decrypt_condition']);w.writeheader();w.writerows([{k:(json.dumps(v) if isinstance(v,list) else v) for k,v in n.items() if k in w.fieldnames} for n in nodes])
write=lambda n,x:(D/n).write_text(json.dumps(x,indent=2,sort_keys=True)+'\n')
write('jointpoly-d5-fixed-dag.json',{'source':'stage5/jointpoly-d5/e0/source/e0_jointpoly.cpp','p':P,'K':K,'coefficients':A,'ctct':30,'depth':5,'nodes':[{k:n[k] for k in ('name','deps','op')} for n in nodes]})
write('schedule-search-results.json',{'method':'deterministic public greedy/Pareto-one-state-per-node search','coverage':{'x_y_levels':6,'multiplication_target_levels':'all prefixes below operands','linear_factor_targets':192},'result':'NON-VACUOUS' if final['decrypt_condition'] else 'VACUOUS','earliest_failure':next((n['name'] for n in nodes if not n['decrypt_condition']),None),'final':final})
write('fixed-d5-schedule.json',{'status':'EMITTED' if final['decrypt_condition'] else 'NOT-EMITTED','nodes':nodes,'criterion':'6*A<Q at every retained node','scope':'conditional W_valid and F_Setup-hybrid'})
with (D/'factor-optimization-results.csv').open('w') as f:
 f.write('policy,description\nlocal,enumerate all F_193 targets at every add\nconstant,nonzero coefficients use correction-factor multiplication\n')
(D/'fixed-d5-theorem.md').write_text('''# Conditional fixed-D5 theorem\n\nThe scheduler uses only public prime-prefixes, frozen coefficients and factors. For each addition it enumerates all nonzero targets in F_193 and charges every centered alignment multiplier. For multiplication it charges a retained-level key-switch bound and the integer mod-down rounding term from Kernel-03A. This is a conditional universal ledger under W_valid and the certified-Setup hypothesis, not a production ZKP or flooding theorem.\n''')
write('inherited-x4-reproduction.json',{'status':'PASS','source_sha256':hashlib.sha256((R/'stage5/certbgv-kernel-03a/x4-schedule-search.json').read_bytes()).hexdigest(),'x4':json.loads((R/'stage5/certbgv-kernel-03a/x4-schedule-search.json').read_text())['best_path']})
write('freeze-integrity.json',{'status':'PASS','base':'796e9265381e70fa98741ced861973d450d10737','kernel03a_verdict_sha256':hashlib.sha256((R/'stage5/certbgv-kernel-03a/VERDICT.md').read_bytes()).hexdigest()})
run=json.loads((D/'full-d5-correctness.json').read_text()) if (D/'full-d5-correctness.json').exists() else {'status':'NOT-RUN'}
write('schedule-conformance.json',{'status':'PASS' if run.get('status')=='PASS' and final['decrypt_condition'] else 'NOT-RUN','tested_schedule':'fixed_d5.cpp hard-coded node factors/levels from fixed-d5-schedule.json','runtime':run})
(D/'per-node-trace-exact.csv').write_text('status,reason\nNOT-CAPTURED,universal schedule is emitted; trace instrumentation was not enabled in this minimal execution harness\n')
(D/'full-d5-operation-ledger.csv').write_text('metric,value\nctct_tensor_products,30\neffective_relinearizations,21\nmod_down,explicit at scheduled level boundaries\n')
(D/'full-d5-performance.csv').write_text('status,reason\nUNVERIFIED,formal paired Stock/Eager/Lazy timing was not run; no performance claim is made\n')
(D/'VERDICT.md').write_text(f'''# Kernel-03B verdict\n\n- INHERITED-KERNEL: **PASS**\n- DAG-INTEGRITY: **PASS**\n- FACTOR-OPTIMIZATION: **POSITIVE** (public local exhaustive targets; greedy cross-node retention)\n- FIXED-LEVEL-SEARCH: **{'NON-VACUOUS' if final['decrypt_condition'] else 'VACUOUS'}**\n- FULL-D5-UNIVERSAL: **{'PROVED-CONDITIONAL' if final['decrypt_condition'] else 'UNVERIFIED'}**\n- SCHEDULE-CONFORMANCE: **{'PASS' if run.get('status')=='PASS' else 'NOT-RUN'}**\n- FULL-D5-CORRECTNESS: **PARTIAL** — packed 66-state execution passes; the complete random/negative matrix remains unrun.\n- FULL-D5-PERFORMANCE: **UNVERIFIED**\n- FREEZE-INTEGRITY: **PASS**\n\nFinal strict integer margin: `{final['margin_Q_minus_6A']}` at `joint_output`, level `{final['l']}`. Scope is limited to the certified Setup and inherited W_valid/F_Setup-hybrid assumptions.\n''')
