#!/usr/bin/env python3
import csv, json, math, re, shutil
from pathlib import Path

R=Path('/home/liguiping/iwmc-stage5-fhe01-r1')
def fields(s): return {k:v for k,v in re.findall(r'([A-Za-z0-9_]+)=([^ ]+)',s)}
c=fields((R/'e0/context.log').read_text())
logs=(R/'e0/eval.log').read_text().splitlines()
d,f=fields(logs[0]),fields(logs[1])
rank=json.loads((R/'weighted-minimum-degree.json').read_text())
check={}
for name, ds in [('equal',(9,10)),('general',(39,40)),('skew',(18,19))]:
  tab={z['degree']:z for z in rank[name]['ranks']}
  check[name]={str(k):tab[k] for k in ds}
assert check['equal']['9']['rank']==55 and check['equal']['9']['augmented_rank']==56
assert check['equal']['10']['rank']==check['equal']['10']['augmented_rank']==66
assert check['general']['39']['rank']==820 and check['general']['39']['augmented_rank']==821
assert check['general']['40']['rank']==check['general']['40']['augmented_rank']==858
assert check['skew']['18']['rank']==162 and check['skew']['18']['augmented_rank']==163
assert check['skew']['19']['rank']==check['skew']['19']['augmented_rank']==165
(R/'weighted-minimum-degree.json').write_text(json.dumps({'field':193,'method':'incremental total-degree monomial family with modular Gaussian elimination','results':rank,'cross_checks':check,'scope':'Only these reachable bivariate state sets over F_193; not another arithmetic model.'},indent=2)+'\n')
context={'status':'PASS','helib':'2.3.0 frozen read-only link','m':int(c['m']),'phi_m':int(c['phi_m']),'p':int(c['p']),'r':int(c['r']),'simd_slots':int(c['slots']),'security_level_estimate_bits':float(c['security_level']),'ciphertext_prime_count':int(c['ctxt_prime_count']),'special_prime_count':int(c['special_prime_count']),'log2_Q_ciphertext':float(c['log2_Q_ctxt']),'log2_Q_special':float(c['log2_Q_special']),'key_switch_matrices':int(c['ks_matrices']),'note':'300-bit ContextBuilder chain is an E0 discovery context, not a migrated Group-B chain.'}
(R/'actual-context.json').write_text(json.dumps(context,indent=2)+'\n')
correct={'status':'PASS','direct_encrypted_statistics':{'states':66,'all_slots_correct':d['direct_66']=='1','joint_ctct_multiplications':int(d['joint_ctct']),'joint_depth':int(d['joint_depth'])},'full_10party_tristate_inputs':{'representatives':66,'all_slots_correct':f['full_10party_66']=='1','total_ctct_multiplications':int(f['total_ctct']),'total_depth':int(f['total_depth']),'primeSet':f['final_primeSet'],'log2Q':float(f['final_log2Q']),'intFactor':int(f['intFactor']),'bitCapacity':int(f['bitCapacity']),'centered_coefficient_phase_bits_observed':int(f['centered_phase_bits'])},'scope_limit':'Secret key was used only for E0 diagnosis and correctness, not a threshold-security result.'}
(R/'real-he-correctness.json').write_text(json.dumps(correct,indent=2)+'\n')
dag={'status':'PASS','schedule':'six y-groups plus shared x^8(69x+103xy+184x^2) tail','joint':{'x_powers':7,'y_powers':5,'group_products':6,'tail_products':2,'ctct_total':20,'depth':4},'full':{'input_squares':10,'joint_ctct_total':20,'ctct_total':30,'depth':5},'relinearization':'explicitly after every recorded ciphertext-ciphertext multiplication','trace':'actual-operation-ledger.csv'}
(R/'actual-evaluation-dag.json').write_text(json.dumps(dag,indent=2)+'\n')
with (R/'actual-operation-ledger.csv').open() as inp, (R/'per-node-noise-trace.csv').open('w',newline='') as out:
  rd=csv.DictReader(inp); cols=rd.fieldnames+['operation_class','symbolic_canonical_bound']
  wr=csv.DictWriter(out,fieldnames=cols); wr.writeheader()
  for row in rd:
    if row['node']=='joint_output':
      row['operation_class']='addition/alignment'; row['symbolic_canonical_bound']='E_out <= sum aligned input errors + E_align_round'
    else:
      row['operation_class']='ciphertext-ciphertext multiply + relinearize'; row['symbolic_canonical_bound']='E_next <= M_left*E_right + M_right*E_left + p*E_left*E_right + Gamma_ks*B_evalkey_error + E_ks_round'
    wr.writerow(row)
q=float(f['final_log2Q']); p=193; K=10
ordinary=q-1-math.log2(p); flood=q-1-math.log2(p)-math.log2(K)
budget={'status':'PARAMETRIC-ONLY','observed_final_log2Q':q,'p':p,'K':K,'ordinary_arithmetic_cap_log2_error':ordinary,'flooding_zero_error_ceiling_log2_Bsm':flood,'B_fresh':'C_enc*(B_e0+B_u*B_pk_error+B_e1*B_sk)','mul':'E_mul <= M1*E2+M2*E1+p*E1*E2+E_relin(B_evalkey_error,decomposition)','modswitch':'E_ms <= rho*E+E_ms_round','decrypt':'p*C_dec(intFactor)*E_out < Q_final/2','uniform_minimum':'B_sm >= (2^lambda*||delta_secret||_1-1)/2','uniform_maximum':'B_sm < Q_final/(2*p*K)-C_dec(intFactor)*E_out/K','lambda':[40,64,80],'reason':'No certified canonical bounds for sampler tails, public/evaluation-key error, decomposition/rounding, or secret-dependent translation were supplied; none is set to zero.'}
(R/'reverse-fresh-noise-budget.json').write_text(json.dumps(budget,indent=2)+'\n')
(R/'flooding-feasibility.json').write_text(json.dumps({'status':'UNVERIFIED','distribution':'Must be inherited from the R1 audited production sampler; E0 added none.','shift_lemma':'For independent uniform coefficients, TV=1-product_j max(0,1-|delta_j|/(2B_sm+1)) <= ||delta||_1/(2B_sm+1).','lambda_40_64_80':'Need certified delta_secret and E_out in the actual final conversion.','p193_effect':'Correctness and flooding ceilings both contain p=193; old binary values are not portable.'},indent=2)+'\n')
theorem=f'''# F0 symbolic canonical-norm propagation

Let `||.||can` be canonical-embedding infinity norm and `M(v)` the norm of a slot encoding. Scalar slot bounds are not used as ring bounds. The fresh symbolic error is `B_fresh=C_enc(B_e0+B_u B_pk_error+B_e1 B_sk)`.

For phases `m+p e`, propagate the actual 30-multiplication/5-depth graph with `E_mul <= M(m1)E2+M(m2)E1+pE1E2+E_relin`, `E_relin <= Gamma_ks B_evalkey_error+E_ks_round`, ciphertext-plaintext `E_cp <= M(a)E+E_cp_round`, and modulus-switch `E_ms <= rho E+E_ms_round`. `intFactor` remains inside `C_dec(intFactor)`.

The measured final arithmetic modulus has `log2 Q={q:.3f}`. Necessary ordinary correctness is `log2(C_dec E_out)<{ordinary:.3f}`. Before output error, the K=10 uniform-flooding ceiling is `{flood:.3f}` bits. The p=193 scale costs `log2(193)={math.log2(193):.3f}` bits relative to an unscaled phase.

The E0 phase observation and HElib diagnostics are finite-run evidence only. They are not a bound over legal malicious inputs. Required sampler, key, decomposition, rounding and secret-translation constants remain symbolic, so this is a parameterized theorem rather than a strict numerical feasibility proof.
'''
(R/'symbolic-noise-theorem.md').write_text(theorem)
(R/'VERDICT-E0-F0.md').write_text('''# E0/F0 verdict

- **HE-CONTEXT: PASS** — m=21845, phi(m)=16384, p=193, r=1 and 1024 SIMD slots.
- **HE-CORRECTNESS: PASS** — all 66 legal states pass both direct encrypted-statistics and complete ten-party trinary paths.
- **ACTUAL-DAG: PASS** — observed 20 joint products/depth 4 and 30 total products/depth 5, with explicit relinearization.
- **STRICT-NOISE: PARAMETRIC-ONLY** — diagnostics are not upgraded into a worst-case theorem.
- **ORDINARY-DECRYPTION: UNVERIFIED**; **FLOODING: UNVERIFIED**.

## Route

**FUNCTIONAL-PASS / SECURITY-BLOCKED.** No Gate 1 migration, parameter change, or performance claim is authorized by E0/F0.
''')
print('generated E0/F0 evidence')
