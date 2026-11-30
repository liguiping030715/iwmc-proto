#!/usr/bin/env python3
import csv, json, statistics
from pathlib import Path

root = Path(__file__).resolve().parent
def stats(path):
    rows = list(csv.DictReader((root / path).open()))
    vals = [float(r['total_ms']) for r in rows]
    return {'trials': len(rows), 'median_ms': statistics.median(vals),
            'mean_ms': statistics.fmean(vals), 'min_ms': min(vals), 'max_ms': max(vals),
            'all_correct': all(r['ok'] == '1' for r in rows)}
out = {'iwmc_msb': stats('msb-raw.csv'),
       'tiered_d5_39_fixed_lazy': stats('raw-performance.csv')}
out['tiered_over_msb_median_ratio'] = out['tiered_d5_39_fixed_lazy']['median_ms'] / out['iwmc_msb']['median_ms']
(root / 'paired-performance-summary.csv').write_text(
    'route,trials,median_ms,mean_ms,min_ms,max_ms,all_correct\n' +
    ''.join(f'{k},{v["trials"]},{v["median_ms"]:.3f},{v["mean_ms"]:.3f},{v["min_ms"]:.3f},{v["max_ms"]:.3f},{v["all_correct"]}\n'
            for k,v in out.items() if isinstance(v,dict)))
(root / 'performance-summary.json').write_text(json.dumps(out, indent=2) + '\n')
print(json.dumps(out, indent=2))
