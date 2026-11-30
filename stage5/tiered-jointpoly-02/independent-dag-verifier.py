#!/usr/bin/env python3
import hashlib,itertools,json,sys
from pathlib import Path
P=193
ROOT=Path(__file__).resolve().parent
D=json.loads((ROOT/"circuit-dag.json").read_text())
nodes=D["nodes"]; ids={n["id"] for n in nodes}
def eval_dag(inputs):
 v={}
 for n in nodes:
  op=n["op"]; kind=op[0]
  if kind=="input":v[n["id"]]=inputs[n["id"]]%P
  elif kind=="const":v[n["id"]]=op[1]%P
  elif kind=="lin":v[n["id"]]=sum(v[a]*c for a,c in op[1])%P
  elif kind=="mul":v[n["id"]]=v[op[1]]*v[op[2]]%P
  else:raise ValueError(kind)
 return v[D["output"]]
def f(ax,ay,bx,by):return int(5*(ax+ay)+bx+by>=11 and 5*ax+bx>=3*(5*ay+by))
def state(k):return [(x,y) for x in range(k+1) for y in range(k+1-x)]
def main():
 deps={};computed=set();mul=0;depth={}
 for n in nodes:
  op=n["op"];kind=op[0]
  if kind=="input" or kind=="const": ds=[]
  elif kind=="lin":ds=[x[0] for x in op[1]]
  elif kind=="mul":ds=[op[1],op[2]];mul+=1
  else:raise AssertionError(kind)
  assert all(x in computed for x in ds),(n["id"],ds)
  actual=0 if not ds else max(depth[x] for x in ds)+(kind=="mul")
  assert actual==n["depth"],(n["id"],actual,n["depth"])
  computed.add(n["id"]);depth[n["id"]]=actual;deps[n["id"]]=ds
 assert mul==29 and depth[D["output"]]==4
 count=0
 for ax,ay in state(3):
  for bx,by in state(7):
   assert eval_dag({"ax":ax,"ay":ay,"bx":bx,"by":by})==f(ax,ay,bx,by)
   count+=1
 raw=0
 for z in itertools.product((-1,0,1),repeat=10):
  ax=sum(x==1 for x in z[:3]);ay=sum(x==-1 for x in z[:3]);bx=sum(x==1 for x in z[3:]);by=sum(x==-1 for x in z[3:])
  assert eval_dag({"ax":ax,"ay":ay,"bx":bx,"by":by})==f(ax,ay,bx,by);raw+=1
 assert count==360 and raw==59049
 ledger=D["ledger"];assert ledger["decision_mul"]==29 and ledger["full_mul"]==39 and ledger["full_depth"]==5
 result={"dag_sha256":hashlib.sha256((ROOT/"circuit-dag.json").read_bytes()).hexdigest(),"nodes":len(nodes),"decision_mul":mul,"decision_depth":depth[D["output"]],"tier_states":count,"raw_inputs":raw,"all_correct":True,"ledger":ledger}
 (ROOT/"dag-verification.json").write_text(json.dumps(result,indent=2,sort_keys=True)+"\n")
 print(json.dumps(result,sort_keys=True))
if __name__=="__main__":main()
