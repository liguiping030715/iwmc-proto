#!/usr/bin/env python3
import math
import json
from pathlib import Path
P=193;R=Path(__file__).resolve().parent
def st(k):return [(x,y) for x in range(k+1) for y in range(k+1-x)]
def f(x,y,c=11,a=3,b=4):return int(x+y>=c and (b-a)*x>=a*y)
def rr(A):
 A=[x[:] for x in A];r=0;pivots=[]
 for c in range(len(A[0])):
  z=next((i for i in range(r,len(A)) if A[i][c]%P),None)
  if z is None:continue
  A[r],A[z]=A[z],A[r];v=pow(A[r][c],P-2,P);A[r]=[v*x%P for x in A[r]]
  for i in range(len(A)):
   if i!=r:
    q=A[i][c];A[i]=[(a-q*b)%P for a,b in zip(A[i],A[r])]
  pivots.append(c);r+=1
 return r,pivots
hi,lo=st(3),st(7)
M=[[f(5*a+c,5*b+d) for c,d in lo] for a,b in hi]
rank,p=rr(M)
classes={}
for i,row in enumerate(M):classes.setdefault(tuple(row),[]).append(i)
assert rank==4
fac={"matrix_shape":[10,36],"rank":rank,"pivot_columns":p,"conditional_row_classes":[v for v in classes.values()],"two_independent_decompositions":["row-condition deduplication plus selector","finite-field row reduction"]}
(R/"rank-factorization.json").write_text(json.dumps(fac,indent=2)+"\n")
# Abstract DAG: explicit nodes, not claimed HE optimized.
nodes=[{"id":"tier1_counts","op":"weighted ternary counts","depth":0},{"id":"tier2_counts","op":"ternary counts","depth":0},{"id":"row_selectors","op":"4 finite-field selectors over tier1 state","depth":"symbolic"},{"id":"rank_terms","op":"4 selector-times-row-function products","depth":"symbolic"},{"id":"sum","op":"add 4 products","depth":"symbolic"}]
(R/"circuit-dag.json").write_text(json.dumps({"kind":"machine-checkable algebraic low-rank plan","nodes":nodes,"correctness_domain":360,"optimization_status":"NOT_HE_COST_CERTIFIED"},indent=2)+"\n")
print(json.dumps({"rank":rank,"classes":len(classes)}))

# Exact rank factorization with independent-row basis and triangular Newton support counts.
def _newton_support(values,k):
 out=0
 for i in range(k+1):
  for j in range(k+1-i):
   q=sum(((-1)**(i-u+j-v))*math.comb(i,u)*math.comb(j,v)*values[u*(2*k-u+3)//2+v] for u in range(i+1) for v in range(j+1))%P
   out+=bool(q)
 return out
basis=[]; basis_ids=[]
for i,row in enumerate(M):
 if rr(basis+[row])[0]>len(basis):
  basis.append(row);basis_ids.append(i)
 if len(basis)==4:break
_,pcs=rr(basis)
B=basis
A=[]
for row in M:
 rhs=[row[c] for c in pcs]
 mat=[[B[j][c] for j in range(4)]+[rhs[t]] for t,c in enumerate(pcs)]
 for col in range(4):
  piv=next(i for i in range(col,4) if mat[i][col]%P)
  mat[col],mat[piv]=mat[piv],mat[col];z=pow(mat[col][col],P-2,P)
  mat[col]=[z*x%P for x in mat[col]]
  for i in range(4):
   if i!=col:
    z=mat[i][col];mat[i]=[(x-z*y)%P for x,y in zip(mat[i],mat[col])]
 A.append([mat[i][4] for i in range(4)])
assert all(sum(A[i][j]*B[j][c] for j in range(4))%P==M[i][c] for i in range(10) for c in range(36))
fac["basis_rows"]=basis_ids
fac["exact_factorization_verified"]=True
fac["tier1_newton_support_per_rank_coordinate"]=[_newton_support([A[i][j] for i in range(10)],3) for j in range(4)]
fac["tier2_newton_support_per_rank_coordinate"]=[_newton_support(B[j],7) for j in range(4)]
(R/"rank-factorization.json").write_text(json.dumps(fac,indent=2)+"\n")
