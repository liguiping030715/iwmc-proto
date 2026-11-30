#!/usr/bin/env python3
import csv
from pathlib import Path
R=Path(__file__).resolve().parent
rows=[]
for K in (5,10,16,20,32,64):
 for G in (1,2,3,4):
  sizes=[K//G+(i<K%G) for i in range(G)]
  tensor=1
  for k in sizes:tensor*=((k+1)*(k+2)//2)
  for cov in (.3,.5,.7,.9):
   for ratio in ("2/3","3/4","4/5","9/10"):
    rows.append({"K":K,"G":G,"layer_sizes":"+".join(map(str,sizes)),"coverage":cov,"consensus":ratio,"tier_state_tensor":tensor,"method":"structured-state count","rank":"NOT_RUN" if tensor>1000000 else "REQUIRES_FUNCTION_INSTANCE","status":"RESOURCE_LIMITED" if tensor>1000000 else "STRUCTURED_ONLY"})
with (R/"parameter-sweep.csv").open("w",newline="") as o:
 w=csv.DictWriter(o,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
print(len(rows))
