#!/usr/bin/env python3
"""Bounded public-level search for the frozen Tiered D5-39 DAG.

This is deliberately a *certificate-first* screen: no candidate is called
executable until it has a positive exact-integer result and a matching C++
schedule is built.  The search keeps the DAG, Context, setup bounds and
W_valid fixed.  It only raises a depth layer by a public offset 0..4, which
is the smallest useful fixed-level family compatible with the Context's
ordered ordinary-prime prefixes.
"""
import csv, json, math
from pathlib import Path

R=Path(__file__).resolve().parent; P=193; N=16384; BSK=1<<12; BERR=1<<20
par=json.loads((R.parent/'certbgv'/'f1-setup'/'actual-parameter-recovery.json').read_text())
q={x['index']:int(x['value']) for x in par['primes']}
Q={l:math.prod(q[i] for i in range(6,l+1)) for l in range(6,12)}
PS=q[12]*q[13]; BR=N*P*(1+BSK)//2
fresh=96*N+P*(BERR*BERR+BERR+BSK*BERR)
dag=json.loads((R/'circuit-dag.json').read_text())

def cd(a,b):return (a+b-1)//b
def cen(a): a%=P; return a if a<=P//2 else a-P
def ks(l):
 s=0
 for g in ((6,7),(8,9),(10,11)):
  d=math.prod(q[i] for i in g if i<=l)
  if d>1:s+=N*(d-1)//2*BERR
 return cd(P*s,PS)
def dn(x,l):
 if x[0]==l:return x
 return (l,96*(cd(x[1],Q[x[0]]//Q[l])+BR),x[2])
def sm(x,c):return(x[0],abs(cen(c))*x[1],x[2])
def add(xs,l):
 xs=[dn(x,l) for x in xs];return(l,sum(x[1] for x in xs),max(x[2] for x in xs))
def mul(a,b,l,lazy):
 a,b=dn(a,l),dn(b,l); raw=a[1]*b[1]
 return(l,96*raw if lazy else 96*(raw+ks(l)+BR),3 if lazy else 2)
def relin(x):return(x[0],96*(x[1]+ks(x[0])+BR),2)
def counts(k,lazy):
 L=(11,k*fresh,2)
 V=(11,k*fresh*fresh,3)
 if lazy: V=relin(V)
 else: V=(11,k*96*(fresh*fresh+ks(11)+BR),2)
 return sm(add([V,L],11),97),sm(add([V,L],11),97)
def run(offset,lazy):
 ax,ay=counts(3,lazy); bx,by=counts(7,lazy); s={'ax':ax,'ay':ay,'bx':bx,'by':by,'one':(11,1,2)}
 low=None
 for n in dag['nodes']:
  op=n['op']; ident=n['id']
  if op[0] in ('input','const'):continue
  lev=min(11,11-n['depth']+offset)
  if op[0]=='lin': x=add([sm(s[a],c) for a,c in op[1]],lev)
  else:x=mul(s[op[1]],s[op[2]],lev,lazy and ident in {'Z0','Z1','Z2','Z3'})
  s[ident]=x
  m=Q[x[0]]-6*x[1]
  if low is None or m<low[1]:low=(ident,m,x)
 final=s['out']
 if lazy:
  final=relin(final);m=Q[final[0]]-6*final[1]
  if m<low[1]:low=('out_relin',m,final)
 return final,low

rows=[]
for route,lazy in [('eager',False),('lazy',True)]:
 for offset in range(5):
  final,low=run(offset,lazy)
  rows.append({'route':route,'level_offset':offset,'output_level':final[0],
               'Q_out':Q[final[0]],'A_out':final[1],'terminal_margin':Q[final[0]]-6*final[1],
               'minimum_node':low[0],'minimum_margin':low[1],
               'certificate_status':'NON_VACUOUS' if low[1]>0 else 'VACUOUS',
               'execution_status':'NOT_IMPLEMENTED'})
with (R/'schedule-search-results.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
out={'scope':'fixed frozen DAG / Context / setup / W_valid; uniform public layer offsets only',
     'candidates':rows,'positive_candidates':[x for x in rows if x['certificate_status']=='NON_VACUOUS'],
     'rule':'A positive screen is necessary, not sufficient: it must still be implemented and execute with the frozen fixed APIs.'}
(R/'candidate-fixed-schedules.json').write_text(json.dumps(out,indent=2)+'\n')
print('positive candidates:',len(out['positive_candidates']))
