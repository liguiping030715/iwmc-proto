#!/usr/bin/env python3
"""Parse the exact-integer NTL trace backend without exposing sampled polys."""
import json,re,math
from pathlib import Path
root=Path('/home/liguiping/iwmc-stage5-fhe01-r1-f1-cert')
rows=[]
for line in (root/'trace.log').read_text().splitlines():
 d=dict(re.findall(r'(case|m|k|trace|trace_bits|coeff_bits|ms)=([^ ]+)',line))
 if not d: continue
 t=int(d['trace']); k=int(d['k']); bits=int(d['trace_bits']); b=1<<math.ceil(bits/(2*k))
 rows.append({'case':d['case'],'m':int(d['m']),'k':k,'trace_exact':str(t),'trace_bits':bits,'intermediate_coeff_bits':int(d['coeff_bits']),'runtime_ms':int(d['ms']),'certificate_B':str(b),'accepts':t<=b**(2*k),'max_norm_gap_bits':math.log2(int(d['m']) if d['m']=='15' else 16384)/(2*k)})
for r in rows:
 if r['case'].startswith('unit_m15'):
  assert int(r['trace_exact'])==8
assert len(rows)==35 and all(r['accepts'] for r in rows)
resource=(root/'trace-resource.log').read_text() if (root/'trace-resource.log').exists() else ''
elapsed=re.search(r'Elapsed .*: ([^\n]+)',resource)
rss=re.search(r'Maximum resident set size \(kbytes\): (\d+)',resource)
(root/'trace-certificate-tests.json').write_text(json.dumps({'backend':'NTL::ZZX MulMod + exact Ramanujan trace','rows':rows,'resources':{'elapsed':elapsed.group(1).strip() if elapsed else 'not-recorded','peak_rss_kib':int(rss.group(1)) if rss else None},'secret_material':'No polynomial coefficients are emitted; only aggregate trace values.'},indent=2)+'\n')
