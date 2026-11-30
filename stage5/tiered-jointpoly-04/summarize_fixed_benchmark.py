#!/usr/bin/env python3
import csv, statistics
from pathlib import Path
R=Path(__file__).resolve().parent
rows=[]
for name in ('stock-eager','fixed-eager','fixed-lazy'):
 with (R/f'{name}-raw.csv').open() as f:
  for r in csv.DictReader(f): r['route']=name;rows.append(r)
with (R/'raw-performance.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
out=[]
for name in ('stock-eager','fixed-eager','fixed-lazy'):
 x=[r for r in rows if r['route']==name]
 vals=[float(r['total_ms']) for r in x]
 out.append({'route':name,'n':len(vals),'all_correct':all(r['ok']=='1' for r in x),
  'aggregation_ms_median':statistics.median(float(r['aggregation_ms']) for r in x),
  'decision_ms_median':statistics.median(float(r['decision_ms']) for r in x),
  'total_ms_median':statistics.median(vals),'total_ms_q1':statistics.quantiles(vals,n=4,method='inclusive')[0],
  'total_ms_q3':statistics.quantiles(vals,n=4,method='inclusive')[2]})
with (R/'paired-performance-summary.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(out[0]));w.writeheader();w.writerows(out)
e=[float(r['total_ms']) for r in rows if r['route']=='fixed-eager'];l=[float(r['total_ms']) for r in rows if r['route']=='fixed-lazy'];s=[float(r['total_ms']) for r in rows if r['route']=='stock-eager']
(R/'fixed-paired-speedup.csv').write_text('trial,eager_over_lazy,stock_over_lazy\n'+'\n'.join(f'{i},{e[i]/l[i]:.12f},{s[i]/l[i]:.12f}' for i in range(10))+'\n')
print(out)
