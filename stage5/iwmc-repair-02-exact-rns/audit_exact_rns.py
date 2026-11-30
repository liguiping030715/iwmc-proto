#!/usr/bin/env python3
import hashlib,json,re
from pathlib import Path
header=Path('/home/liguiping/iwmc-stage4-v3.2-live/build/B_single/B_post_reduction_single_q96_v3_2.generated.h')
live=Path('/home/liguiping/iwmc-stage4-v3.2-live/build/B_single/live-params.h')
h=header.read_text(); l=live.read_text()
q=int(re.search(r'modulus q = ([0-9]+)',h).group(1)); d=int(re.search(r'degree d = (\d+)',h).group(1)); m1=int(re.search(r's1: m1 = (\d+)',h).group(1)); rows=int(re.search(r'IWMC_ROWS (\d+)',l).group(1))
n=16384; primes=6; channels=2; core=51200; quot=n*primes*channels
out={'source_sha256':{'generated_header':hashlib.sha256(header.read_bytes()).hexdigest(),'live_params':hashlib.sha256(live.read_bytes()).hexdigest()},'q_zk':q,'degree':d,'existing_s1_polynomials':m1,'projection_rows':rows,'core_coefficients':core,'rns_primes':primes,'channels':channels,'quotient_coefficients':quot,'minimum_polynomials_degree64':(core+quot)//d,'status':'PARAMETER_REGENERATION_REQUIRED'}
assert q==(1<<96)+765 and quot==196608 and out['minimum_polynomials_degree64']==3872
Path(__file__).with_name('real-proof-tests.json').write_text(json.dumps({'status':'NOT_RUN','reason':'no regenerated exact-RNS LaZer parameters or proof implementation','layout_audit':out},indent=2)+'\n')
print(json.dumps(out,indent=2))
