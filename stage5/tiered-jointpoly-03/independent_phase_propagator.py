#!/usr/bin/env python3
"""Independent, integer-only replay of the executed Tiered D5-39 schedule.

This deliberately does not import the primary certificate generator.  It
reconstructs state transitions from the frozen DAG, Context primes and the
source-level fixed-operation policy.
"""
import csv, json, math
from pathlib import Path

R=Path(__file__).resolve().parent; P=193; N=16384; BSK=1<<12; BERR=1<<20
par=json.loads((R.parent/'certbgv'/'f1-setup'/'actual-parameter-recovery.json').read_text())
prime={x['index']:int(x['value']) for x in par['primes']}
MOD={l:math.prod(prime[i] for i in range(6,l+1)) for l in range(6,12)}
SP=prime[12]*prime[13]; ROUND=N*P*(1+BSK)//2
FRESH=96*N+P*(BERR*BERR+BERR+BSK*BERR)
DAG=json.loads((R/'circuit-dag.json').read_text())

def ceildiv(a,b): return (a+b-1)//b
def centered(a):
 a%=P
 return a if a<=P//2 else a-P
def ks(l):
 s=0
 for group in ((6,7),(8,9),(10,11)):
  d=math.prod(prime[i] for i in group if i<=l)
  if d>1:s+=N*(d-1)//2*BERR
 return ceildiv(P*s,SP)
def down(x,l,name):
 if x['l']==l:return x
 # Source calls modDownFixed then factorAlignFixed(1). The latter is charged
 # by the exact public maximum centered multiplier 96.
 return {'n':name,'l':l,'a':96*(ceildiv(x['a'],MOD[x['l']]//MOD[l])+ROUND),'parts':x['parts'],'op':'moddown+align'}
def smul(x,c,name):return {'n':name,'l':x['l'],'a':abs(centered(c))*x['a'],'parts':x['parts'],'op':'scalar'}
def summ(xs,l,name):
 ys=[down(x,l,x['n']+'@'+str(l)) for x in xs]
 return {'n':name,'l':l,'a':sum(y['a'] for y in ys),'parts':max(y['parts'] for y in ys),'op':'add'}
def prod(a,b,l,name,lazy):
 a=down(a,l,a['n']+'@'+str(l));b=down(b,l,b['n']+'@'+str(l)); raw=a['a']*b['a']
 if lazy:return {'n':name,'l':l,'a':96*raw,'parts':3,'op':'tensor+align'}
 return {'n':name,'l':l,'a':96*(raw+ks(l)+ROUND),'parts':2,'op':'tensor+relin+align'}
def relin(x,name):return {'n':name,'l':x['l'],'a':96*(x['a']+ks(x['l'])+ROUND),'parts':2,'op':'relin+align'}
def emit(rows,x,deps):
 rows.append({'name':x['n'],'op':x['op'],'level':x['l'],'Q':MOD[x['l']],'A':x['a'],'parts':x['parts'],'deps':deps,'margin':MOD[x['l']]-6*x['a']})
def counts(k,label,lazy,rows):
 L={'n':'L'+label,'l':11,'a':k*FRESH,'parts':2,'op':'input-add'}
 Vbase={'n':'V'+label+'_pre','l':11,'a':k*FRESH*FRESH,'parts':3,'op':'lazy-square-sum'}
 V=relin(Vbase,'V'+label) if lazy else {'n':'V'+label,'l':11,'a':k*96*(FRESH*FRESH+ks(11)+ROUND),'parts':2,'op':'eager-square-sum'}
 emit(rows,L,['z']);emit(rows,V,['z'])
 X=smul(summ([V,L],11,'x'+label+'_sum'),97,'x'+label)
 Y=smul(summ([V,L],11,'y'+label+'_sum'),97,'y'+label)
 emit(rows,X,[V['n'],L['n']]);emit(rows,Y,[V['n'],L['n']]);return X,Y
def route(lazy):
 rows=[]; ax,ay=counts(3,'a',lazy,rows);bx,by=counts(7,'b',lazy,rows)
 st={'ax':ax,'ay':ay,'bx':bx,'by':by,'one':{'n':'one','l':11,'a':1,'parts':2,'op':'const'}}
 for q in DAG['nodes']:
  ident,op,d=q['id'],q['op'],q['depth']
  if op[0] in ('input','const'):continue
  lev=11-d
  if op[0]=='lin': x=summ([smul(st[n],c,ident+'_'+n) for n,c in op[1]],lev,ident)
  else: x=prod(st[op[1]],st[op[2]],lev,ident,lazy and ident in {'Z0','Z1','Z2','Z3'})
  st[ident]=x;emit(rows,x,op[1:] if op[0]=='mul' else [n for n,c in op[1]])
 if lazy:
  st['out_relin']=relin(st['out'],'out_relin');emit(rows,st['out_relin'],['out']);final=st['out_relin']
 else:final=st['out']
 return rows,final

diff=[]
all_routes={}
for route_name,lazy in [('eager',False),('lazy',True)]:
 rows,final=route(lazy);all_routes[route_name]=(rows,final)
 cert=json.loads((R/(route_name+'-universal-certificate.json')).read_text())
 by={x['name']:x for x in cert['nodes']}
 for x in rows:
  y=by.get(x['name']); diff.append({'route':route_name,'node':x['name'],'Q_equal':bool(y and int(y['Q'])==x['Q']),'A_equal':bool(y and int(y['A'])==x['A']),'primary_A':None if not y else y['A'],'independent_A':str(x['A'])})
 with (R/(route_name+'-independent-phase.json')).open('w') as f:json.dump({'final':final,'nodes':rows},f,indent=2)
with (R/'propagation-differential-audit.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=diff[0]);w.writeheader();w.writerows(diff)
if not all(x['Q_equal'] and x['A_equal'] for x in diff):raise SystemExit('differential mismatch')

# A source-independent attribution ledger: ratios use the largest named input
# bound when that input exists; linear-only source-free rows are marked NA.
growth=[]
for route_name,(rows,final) in all_routes.items():
 by={x['name']:x for x in rows}
 for x in rows:
  parents=[by[d] for d in x['deps'] if d in by]
  pin=max((z['A'] for z in parents),default=None)
  growth.append({'route':route_name,'node':x['name'],'op':x['op'],
                 'level':x['level'],'parts':x['parts'],'Q':x['Q'],'A':x['A'],
                 'input_A_max':'' if pin is None else pin,
                 'amplification':'' if not pin else x['A']/pin,
                 'relative_margin_bits':math.log2(x['Q'])-math.log2(6*x['A']),
                 'margin':x['margin'],'deps':'|'.join(x['deps'])})
with (R/'phase-growth-attribution.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(growth[0]));w.writeheader();w.writerows(growth)

def log2i(x): return math.log2(int(x))
e_rows,e_final=all_routes['eager']; l_rows,l_final=all_routes['lazy']
e_by={x['name']:x for x in e_rows}; l_by={x['name']:x for x in l_rows}
e_min=min(e_rows,key=lambda x:x['margin']); l_min=min(l_rows,key=lambda x:x['margin'])
ratio=l_final['a']/e_final['a']
audit=f'''# Terminal bound audit — Tiered D5-39

This audit recomputes terminal values from exact integers.  Correctness uses
the exact predicate `Q - 6A > 0`; decimal logarithms below are explanatory
only.

| route | terminal node | log2(Q) | log2(A) | relative margin `log2(Q/(6A))` |
|---|---:|---:|---:|---:|
| Fixed-Eager | `{e_final['n']}` | {log2i(MOD[e_final['l']]):.10f} | {log2i(e_final['a']):.10f} | {log2i(MOD[e_final['l']])-log2i(6*e_final['a']):.10f} |
| Fixed-Lazy | `{l_final['n']}` | {log2i(MOD[l_final['l']]):.10f} | {log2i(l_final['a']):.10f} | {log2i(MOD[l_final['l']])-log2i(6*l_final['a']):.10f} |

The Lazy-to-Eager terminal ratio is `{ratio:.12g}`.  This is approximately
`96`, and Lazy is therefore **worse**, not better, under this conservative
universal propagation model.

## Origin of the 96-fold terminal difference

The executed eager schedule relinearizes and factor-aligns each `Z0..Z3`
before their final linear sum.  Its final `out` is a two-component linear
addition and requires no final key-switch.

The executed lazy schedule keeps `Z0..Z3` three-component through `out`, then
performs `out_relin = reLinearizeFixed(out)` and calls
`factorAlignFixed(1)`.  The fixed API's public worst-case centered alignment
multiplier is 96.  At that point the relinearization additive terms are much
smaller than the accumulated raw phase, so this additional factor dominates
and gives the observed ratio.  Runtime latency and the universal phase bound
therefore point in different directions: lazy has fewer key switches, but its
final factor alignment enlarges the conservative bound.

## Minimum margins

* Eager minimum absolute margin: `{e_min['name']}` (`{e_min['margin']}`).
* Lazy minimum absolute margin: `{l_min['name']}` (`{l_min['margin']}`).

Both terminal margins are negative.  This audit corrects any earlier wording
that characterized Lazy as having a better universal terminal bound.  It does
not invalidate the previously observed honest-execution correctness.
'''
(R/'phase-growth-summary.json').write_text(json.dumps({
 'routes': {route: {
   'first_negative_node':next((x['name'] for x in rows if x['margin']<=0),None),
   'minimum_absolute_margin_node':min(rows,key=lambda x:x['margin'])['name'],
   'maximum_amplification_node':max((x for x in growth if x['route']==route and x['amplification']!=''),key=lambda x:x['amplification'])['node'],
   'terminal_node':final['n']
 } for route,(rows,final) in all_routes.items()}
},indent=2)+'\n')
(R/'terminal-bound-audit.md').write_text(audit)

# Retain a primitive-level representation without conflating the outer DAG
# operation with its fixed-API expansion.
expanded=[]
for route_name,(rows,_) in all_routes.items():
 for x in rows:
  primitive={'input-add':['addFixed'], 'lazy-square-sum':['tensorFixed','addFixed'],
             'eager-square-sum':['tensorFixed','reLinearizeFixed','factorAlignFixed','addFixed'],
             'scalar':['scalarMulFixed'], 'add':['factorAlignFixed','addFixed'],
             'tensor+align':['tensorFixed','factorAlignFixed'],
             'tensor+relin+align':['tensorFixed','reLinearizeFixed','factorAlignFixed'],
             'relin+align':['reLinearizeFixed','factorAlignFixed'],
             'const':['constant']}.get(x['op'],[x['op']])
  expanded.append({'route':route_name,'outer_node':x['name'],'outer_op':x['op'],
                   'primitive_ops':primitive,'level':x['level'],'parts':x['parts'],
                   'deps':x['deps']})
(R/'expanded-full-execution-dag.json').write_text(json.dumps({'schema':1,'nodes':expanded},indent=2))
print('PASS independent replay:',len(diff),'nodes')
