#!/usr/bin/env python3
import itertools,json,math
from pathlib import Path
R=Path(__file__).resolve().parent; P=193
W=[5,5,5]+[1]*7
def F(x,y,c=11,a=3,b=4):return int(x+y>=c and (b-a)*x>=a*y)
def inv(x):return pow(x%P,P-2,P)
def states(k):return [(x,y) for x in range(k+1) for y in range(k+1-x)]
def all_raw(weights):
 for z in itertools.product((-1,0,1),repeat=len(weights)):
  yield z,sum(w for w,v in zip(weights,z) if v==1),sum(w for w,v in zip(weights,z) if v==-1)
def top(weights,c=11,a=3,b=4):
 q=0
 for z,x,y in all_raw(weights):
  if F(x,y,c,a,b):q+=(-1)**z.count(0)*pow(inv(2),sum(v!=0 for v in z),P)
 return q%P
def transform_degree(weights,c=11,a=3,b=4):
 k=len(weights);v=[]
 for z,x,y in all_raw(weights):v.append(F(x,y,c,a,b))
 for i in range(k):
  st=3**i
  for b0 in range(0,3**k,3*st):
   for off in range(st):
    fm,f0,fp=v[b0+off],v[b0+st+off],v[b0+2*st+off]
    v[b0+off]=f0;v[b0+st+off]=(fp-fm)*inv(2)%P;v[b0+2*st+off]=(fp+fm)*inv(2)-f0;v[b0+2*st+off]%=P
 best=-1
 for n,q in enumerate(v):
  if q:
   d=0
   for _ in weights:d+=n%3;n//=3
   best=max(best,d)
 return best
def rank(A):
 A=[r[:] for r in A];m=len(A);n=len(A[0]);rr=0
 for j in range(n):
  piv=next((i for i in range(rr,m) if A[i][j]%P),None)
  if piv is None:continue
  A[rr],A[piv]=A[piv],A[rr];t=inv(A[rr][j]);A[rr]=[x*t%P for x in A[rr]]
  for i in range(m):
   if i!=rr and A[i][j]%P:
    u=A[i][j];A[i]=[(x-u*y)%P for x,y in zip(A[i],A[rr])]
  rr+=1
  if rr==m:break
 return rr
def newton_degree(k,c,a,b):
 # global triangle degree
 best=-1; coeff={}
 for i in range(k+1):
  for j in range(k+1-i):
   q=sum((-1)**(i-u+j-v)*math.comb(i,u)*math.comb(j,v)*F(u,v,c,a,b) for u in range(i+1) for v in range(j+1))%P
   if q:best=max(best,i+j);coeff[(i,j)]=q
 return best,coeff
def main():
 hi,lo=states(3),states(7)
 M=[[F(5*x1+x2,5*y1+y2) for x2,y2 in lo] for x1,y1 in hi]
 gstates={(5*x1+x2,5*y1+y2) for x1,y1 in hi for x2,y2 in lo}
 td=top(W);rd=transform_degree(W);gd,gc=newton_degree(22,11,3,4)
 assert len(hi)*len(lo)==360 and len(gstates)==270 and td==176 and rd==20 and gd==22 and gc[(22,0)]==88 and rank(M)==4
 counter=[[F(2*x1+x2,2*y1+y2,5,1,2) for x2,y2 in lo] for x1,y1 in hi]
 assert rank(counter)==10
 out={"weights":W,"raw_inputs":3**10,"tier_states":[len(hi),len(lo)],"tier_tensor_states":360,"global_weighted_states":len(gstates),"top_coefficient":td,"raw_degree":rd,"global_degree":gd,"global_slice_22_0":gc[(22,0)],"tier_matrix_rank":rank(M),"counterexample_rank":rank(counter),"effective_institutions":10}
 (R/"t01-results.json").write_text(json.dumps(out,indent=2,sort_keys=True)+"\n")
 print(json.dumps(out,sort_keys=True))
if __name__=="__main__":main()
