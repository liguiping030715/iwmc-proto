#!/usr/bin/env python3
import csv, hashlib, json, math, re, sys
from pathlib import Path

OUT=Path('/home/liguiping/iwmc-stage5-fhe01-r1-cert-num')
E0=Path('/home/liguiping/iwmc-stage5-fhe01-r1')
HE=Path('/home/liguiping/iwmc-helib-v2.3.0')
def dump(n,x): (OUT/n).write_text(json.dumps(x,indent=2,sort_keys=True)+'\n')
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
rx=re.compile(r'^(\S+) trace_k16=(\d+) bits=(\d+) bound_bits=(\d+) accepted=(\d+)$')
records=[]
for line in (OUT/'setup-raw-traces.log').read_text().splitlines():
 m=rx.match(line)
 if not m: raise SystemExit('malformed raw aggregate')
 tag,t,bits,b,ok=m.groups(); t=int(t); b=int(b)
 records.append({'tag':tag,'trace_order':16,'trace':str(t),'trace_bits':int(bits),'bound_bits':b,'predeclared_bound':f'2^{b}','criterion':'T_16 <= B^32','accepted':bool(int(ok)),'trace_implied_power2_bound':f'2^{math.ceil(t.bit_length()/32)}'})
if len(records)!=5 or records[0]['tag']!='secret_key' or any(x['tag']!='RLWE_error' for x in records[1:]) or not all(x['accepted'] for x in records): raise SystemExit('unexpected or rejected minimal setup')
ctx=json.loads((E0/'actual-context.json').read_text())
stdout=(OUT/'num-min.stdout.log').read_text()
if 'direct_66=1 joint_ctct=20 joint_depth=4' not in stdout or 'full_10party_66=1 total_ctct=30 total_depth=5' not in stdout: raise SystemExit('D5 run failed')
m=re.search(r'final_primeSet=(\[[^]]+\]).*final_log2Q=([0-9.]+).*intFactor=(\d+).*bitCapacity=(\d+).*centered_phase_bits=(\d+)',stdout)
if not m: raise SystemExit('missing D5 diagnostic')

dump('certified-setup-manifest.json',{'scope':'isolated F_Setup-hybrid diagnostic; no frozen or production file modified','configuration':{k:ctx[k] for k in ['m','phi_m','p','r','simd_slots','security_level_estimate_bits']},'predeclared_policy':{'B_sk_can_inf':'2^12','B_each_RLWE_error_can_inf':'2^20','trace_order':16},'minimal_setup_calls':['GenSecKey(193,1)','GenKeySWmatrix(2,1,0,0,193)'],'source_sha256':{'instrumented_keys':sha(OUT/'source/keys_num.cpp'),'harness':sha(OUT/'source/num_min.cpp'),'frozen_keys':sha(HE/'src/keys.cpp')},'non_disclosure':'Only aggregate exact traces are retained; no secret or error coefficients are written.'})
dump('evaluation-key-usage.json',{'status':'PASS (isolated minimum)','D5_requirements':{'rotations':0,'frobenius':0,'key_switches':['s^2 -> s'],'ctct_multiplications':30,'multiplicative_depth':5},'generated':{'public_key_RLWE_errors':1,'key_switch_matrices':1,'columns_per_matrix':3,'evaluation_key_RLWE_errors':3,'total_RLWE_errors':4},'full_default_setup_comparison':{'historical_matrices':35,'historical_error_items':105,'not_required_for_this_D5':True}})
dump('setup-certification-results.json',{'status':'CERTIFIED-CONDITIONAL','condition':'F_Setup-hybrid under the explicit source-embedded T_16 rejection policy; not a distributional proof for stock HElib setup.','records':records,'counts':{'secret_key':1,'public_key_error':1,'evaluation_key_errors':3},'setup_failure_probability':'UNQUANTIFIED: frozen bounded samplers use floating embedding checks and no finite-precision tail theorem is supplied.'})
dump('plaintext-norm-bounds.json',{'status':'CONDITIONAL-REPRESENTATION-BOUND','p':193,'N':16384,'centered_coefficient_bound':96,'conditional_bound':'96*N = 1572864','conditional_log2_bound':math.log2(96*16384),'theorem':'If the actual plaintext lift is a centered powerful-basis representative with coefficients in [-96,96], ||m||_can <= sum |m_j| <= 96N.','blocking_gap':'The HElib slot encoder/lift has not yet been proved equal to this representative for every candidate ZKP-legal witness. This bound is not substituted into A_out.'})
(OUT/'digit-decomposition-theorem.md').write_text('''# Digit decomposition and rounding\n\nThe actual context uses three key-switch digits `[6,7]`, `[8,9]`, `[10,11]`. For digit modulus `Q_i`, centered digit coefficients lie in `[-floor(Q_i/2), floor(Q_i/2)]`; therefore the deterministic standard-basis canonical bound is `N floor(Q_i/2)`. This is a valid but coarse support bound.\n\nThe frozen implementation performs key-switch mod-up and mod-down in `Ctxt.cpp`; the current trace records one execution only. It does not prove that every legal ciphertext takes the same prime-set and rounding path. Special primes seen transiently in a Ctxt must not be treated as final decryption modulus.\n''')
sched={'status':'TRACE-EXACT-ONLY','observed_run':{'prime_set':m.group(1),'reported_log2Q_including_present_primes':float(m.group(2)),'intFactor':int(m.group(3)),'bitCapacity':int(m.group(4)),'centered_phase_bits':int(m.group(5))},'fixed_schedule_status':'UNPROVED','blocking_gap':'No source proof covers all legal inputs for prime-set, intFactor, mod-up/down and rounding behavior; Q_out excluding transient special primes is not certified.'}
dump('fixed-evaluation-schedule.json',sched)
ledger=list(csv.DictReader((OUT/'actual-operation-ledger.csv').open()))
with (OUT/'trace-exact-phase-bounds.csv').open('w',newline='') as f:
 w=csv.writer(f); w.writerow(['node','depth','prime_count','log2Q','intFactor','bitCapacity','log2NoiseBound','status'])
 for x in ledger:w.writerow([x[k] for k in ['node','depth','prime_count','log2Q','intFactor','bitCapacity','log2NoiseBound']]+['diagnostic observation, not universal bound'])
with (OUT/'universal-phase-bounds.csv').open('w',newline='') as f:
 w=csv.writer(f); w.writerow(['node','universal_log2_phase_bound','status','missing_term'])
 for x in ledger:w.writerow([x['node'],'','UNINSTANTIATED','all-input encoder lift plus fixed mod-switch/rounding schedule'])
dump('reverse-witness-budget.json',{'status':'UNINSTANTIATED','criterion':'3*A_out < Q_out/2','certified_setup_constants':{'B_sk':'2^12','B_pk_error':'2^20','B_evalkey_error':'2^20'},'candidate_witness_set':'not bound to p=193 ZKP; no Gate 1 applicability claim','precise_gaps':['universal actual slot-lift canonical norm','fixed all-input prime-set/intFactor/mod-down schedule','final Q_out excluding special primes and rounding recurrence'],'observed_only':sched['observed_run']})
(OUT/'ordinary-correctness-certificate.md').write_text('''# Ordinary correctness certificate\n\nA new isolated setup passed the source-predeclared exact `T_16` policy: `B_sk=2^12`, `B_pk=B_evk=2^20`. It used exactly one public-key error and one three-column `s^2 -> s` matrix. The D5 harness accepted all 66 direct states and 66 ten-party representatives, using 30 ciphertext-ciphertext multiplications at depth 5. These are conditional setup and functional facts only.\n\nThe intended universal conclusion is `3 A_out < Q_out/2`. It is **not** signed. Two exact blockers remain: the concrete slot-encoder lift has not been universally linked to the `96N` powerful-basis bound, and the all-input prime-set/intFactor/mod-up/down rounding trajectory is not proved fixed. The observed Ctxt retains special primes, so its reported product cannot safely stand for final `Q_out`. No noise ledger, finite test, or observed phase is promoted to a theorem.\n''')
(OUT/'VERDICT.md').write_text('''# F1-CERT-NUM verdict\n\n- CERTIFIED-SETUP: **CERTIFIED-CONDITIONAL**\n- MINIMAL-EVALUATION-KEYS: **PASS**\n- TRACE-EXACT-LEDGER: **PASS**\n- UNIVERSAL-PHASE-BOUND: **UNVERIFIED**\n- ORDINARY-CORRECTNESS: **UNVERIFIED**\n\nFinal status: **UNVERIFIED**. The remaining gap is precisely the universal encoder-lift and fixed scheduling/rounding proof required to instantiate `A_out`; no flooding, Gate 1 migration, Hybrid change, or production modification was performed.\n''')
print('generated NUM bundle')
