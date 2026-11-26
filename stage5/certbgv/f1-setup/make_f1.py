#!/usr/bin/env python3
import csv,json,math,hashlib,re
from pathlib import Path
R=Path('/home/liguiping/iwmc-stage5-fhe01-r1-f1')
E=Path('/home/liguiping/iwmc-stage5-fhe01-r1')
SRC=Path('/home/liguiping/iwmc-helib-v2.3.0')
log=(R/'f1-probe.log').read_text().splitlines()
primes=[]; digits=[]; ks=[]
for x in log:
 if x.startswith('prime '): primes.append({'index':int(re.search(r'index=(\d+)',x)[1]),'value':int(re.search(r'value=(\d+)',x)[1])})
 if x.startswith('digit '): digits.append({'index':int(re.search(r'index=(\d+)',x)[1]),'set':re.search(r'set=(\[[^]]+\])',x)[1],'log2Q':float(re.search(r'log2Q=([^ ]+)',x)[1])})
 if x.startswith('ks '): ks.append({'index':int(re.search(r'index=(\d+)',x)[1]),'columns':int(re.search(r'cols=(\d+)',x)[1]),'ptxt':int(re.search(r'ptxt=(\d+)',x)[1]),'heuristic_log2_noise':float(re.search(r'log2_noise_heuristic=([^ ]+)',x)[1])})
head=next(x for x in log if x.startswith('ctxt_set='))
N=16384; m=21845; p=193
sk=math.sqrt(N*math.log(N)/2)
gauss=3.2*m*math.sqrt(math.log(N))
manifest={str(x):hashlib.sha256(x.read_bytes()).hexdigest() for x in [E/'actual-context.json',E/'actual-evaluation-dag.json',SRC/'src/sample.cpp',SRC/'src/keys.cpp',SRC/'src/Ctxt.cpp',SRC/'include/helib/keySwitching.h']}
(R/'freeze-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
params={'source':'f1-probe.log; rebuilt independent discovery context with the E0 ContextBuilder request','ciphertext_primeSet':'[6,7,8,9,10,11]','special_primeSet':'[12,13]','primes':primes,'digits':digits,'key_switch_matrix_count':len(ks),'columns_per_matrix':sorted(set(x['columns'] for x in ks)),'key_switch_plaintext_spaces':sorted(set(x['ptxt'] for x in ks)),'key_switch_noise_bounds_are':'HElib heuristic fields; not F1 strict constants','intFactor_sources':['src/Ctxt.cpp:1558-1574 tensor product','src/Ctxt.cpp:393-555 mod-down','src/keys.cpp:1410-1418 decrypt normalization'],'sampler_sources':['src/sample.cpp:342-405 small bounded','src/sample.cpp:445-509 Gaussian bounded','src/keys.cpp:20-48 RLWE1','src/keys.cpp:1159-1270 key switching matrix generation']}
(R/'actual-parameter-recovery.json').write_text(json.dumps(params,indent=2)+'\n')
sampler=f'''# Setup sampler audit

## Recovered construction

The independent F1 probe rebuilt the same E0 ContextBuilder request (`m=21845,p=193,r=1,bits=300,c=3`) and `GenSecKey(); addSome1DMatrices()`. It produced 35 switching matrices, each with 3 columns: 105 RLWE error polynomials. Together with one secret-key sample and one public-key RLWE error, the minimum setup union is 107 sampled error/secret objects; this does not count ephemeral encryption errors.

* `src/keys.cpp:1139–1155`: `GenSecKey` calls `sampleSmallBounded` when `skHwt=0`.
* `src/keys.cpp:1159–1270`: every key-switch column is made by `RLWE1`; `context.getDigits().size()` gives three columns.
* `src/keys.cpp:20–48`: `RLWE1` calls `sampleGaussianBounded`, after scaling sigma by `sqrt(m)` in the non-power-of-two case.
* `src/sample.cpp:342–405,445–509`: bounded samplers resample against `embeddingLargestCoeff` using `double`; comments say the bound “should be good with probability at least 1/2”. A failure after 1000 attempts aborts.

The returned nominal bounds are `B_sk=sqrt(N ln N/2)={sk:.6f}` and `B_gauss=3.2*m*sqrt(ln N)={gauss:.6f}`; the 3-column key-switch ledger reports `log2(noiseBound)=25.3248`, which includes p=193 scaling. These are **not** certified tail bounds: the acceptance predicate and its embedding computation are floating-point, and this audit has no interval/error proof for it.

## Good event and probability status

Define `G_setup(B_sk,B_pk,B_evk)` to mean that the actual canonical norms of the secret key, public-key RLWE error, and all 105 key-switch RLWE errors are bounded by the stated values. Conditional on `G_setup`, the phase theorem is deterministic. For epsilon targets 2^-40, 2^-64, 2^-80 and 2^-128, `Pr[not G_setup]` is **UNVERIFIED**: a single-coefficient tail is neither supplied nor substituted for the 107-object union. No distribution-changing bounded sampler or hybrid is introduced in F1.
'''
(R/'setup-sampler-audit.md').write_text(sampler)
setup={'status':'CONDITIONAL-ONLY','G_setup':'||s||can<=B_sk AND ||e_pk||can<=B_pk AND max over 105 key-switch RLWE errors ||e_j||can<=B_evk','nominal_sampler_bounds':{'B_sk':sk,'B_gauss_before_p':gauss,'log2_B_sk':math.log2(sk),'log2_B_gauss':math.log2(gauss)},'union_objects':{'secret_keys':1,'public_key_errors':1,'key_switch_matrices':35,'columns_per_matrix':3,'key_switch_errors':105,'minimum_total':107},'epsilon_setup':{'2^-40':'UNVERIFIED','2^-64':'UNVERIFIED','2^-80':'UNVERIFIED','2^-128':'UNVERIFIED'},'reason':'floating embeddingLargestCoeff acceptance has no certified numerical-error or distribution/tail proof in the frozen evidence'}
(R/'setup-good-event.json').write_text(json.dumps(setup,indent=2)+'\n')
logC=2*math.log2(N)+(N-1)*(math.log2(N)+0.5*math.log2(N))
ring={'ring':'Z[X]/Phi_21845(X)','m':m,'N':N,'coefficient_to_canonical_inf_bound':'||a||can,infty <= N ||a||coeff,infty <= sqrt(N)||a||coeff,2','canonical_to_coefficient_inf_bound':'||a||coeff,infty <= C_inv ||a||can,infty','certified_C_inv':'N^2*(N*sqrt(N))^(N-1)','log2_certified_C_inv':logC,'proof':'Trace Gram matrix has integer entries bounded by N; Hadamard gives cofactor <=(N sqrt(N))^(N-1), |det|>=1, and each trace coordinate <=N||a||can.','powerful_basis':'Not used as a shortcut. No floating matrix norm is promoted to a certificate.','consequence':'This general analytic inverse constant is finite but far exceeds log2(Q_out) and is therefore vacuous for a concrete budget.'}
(R/'ring-norm-certificate.json').write_text(json.dumps(ring,indent=2)+'\n')
rows=list(csv.DictReader((E/'per-node-noise-trace.csv').open()))
with (R/'concrete-node-bounds.csv').open('w',newline='') as out:
 w=csv.writer(out);w.writerow(['node','depth','primeSet_size','log2Q_observed','strict_phase_expression','numerical_status'])
 for z in rows:
  expr='sum aligned phase errors + rounding' if z['node']=='joint_output' else 'M_l E_r + M_r E_l + p E_l E_r + Gamma_ks B_evk + E_ks_round'
  w.writerow([z['node'],z['depth'],z['prime_count'],z['log2Q'],expr,'SYMBOLIC; setup/norm constants not certified'])
theorem=f'''# Conditional phase-propagation theorem

Assume `G_setup` and exact canonical-norm bounds for every public encoding and modulus-switch rounding term. For phases `mu+p e`, preserve semantics by tracking the message scale separately: HElib BGV decrypts after multiplying by `(intFactor*Q)^(-1) mod p` (`src/keys.cpp:1410–1418`). Tensor products update `intFactor <- intFactor_1 intFactor_2 Q mod p` (`src/Ctxt.cpp:1558–1574`); real mod-down uses scale-down/rounding (`src/Ctxt.cpp:393–555`).

Addition is triangular. Public coefficient multiplication is bounded by its canonical encoding norm. A product has error `M_1 E_2+M_2 E_1+pE_1E_2`; relinearization first mod-ups by special primes and then adds `breakIntoDigits` times the switch-key error (`src/Ctxt.cpp:720–840`). Mod-switching adds an explicit rounding term. Applying these relations to every row of `concrete-node-bounds.csv` is valid only with these terms retained.

The final semantic condition is `p*C_dec(intFactor)*E_out < Q_out/2`, rather than a comparison against HElib's heuristic `noiseBound`. The available generic coefficient/canonical conversion has log2 constant {logC:.0f}, whereas the observed final E0 log2 modulus is about 422.994. Thus this certified coarse route is numerically vacuous before any nonzero encryption error is admitted. A public trace cannot cure this: it describes one run and is not a uniform input bound.
'''
(R/'phase-propagation-theorem.md').write_text(theorem)
budget={'status':'VACUOUS-CONDITIONAL-ENVELOPE','Q_out_log2_observed':422.994,'p':193,'semantic_condition':'p*C_dec(intFactor)*E_out < Q_out/2','necessary_log2_Eout_plus_Cdec':422.994-1-math.log2(193),'canonical_inverse_log2_bound':logC,'maximum_fresh_phase_norm':'No positive certified numerical value follows after the generic conversion; any claimed value would require sharper authenticated ring/encoding/rounding constants.','witness_range':'UNVERIFIED; therefore no claim that the range contains the honest encryption distribution.','setup_sensitivity':'All epsilon targets inherit the unverified setup-tail certificate.'}
(R/'reverse-witness-budget.json').write_text(json.dumps(budget,indent=2)+'\n')
(R/'ordinary-correctness-feasibility.json').write_text(json.dumps({'status':'UNVERIFIED','conditional_generic_envelope':'VACUOUS','counterexample_found':False,'reason':'E0 correctness confirms finite cases only; F1 lacks a certified sampler/embedding and sharp conversion certificate needed for a positive adversarial witness range.'},indent=2)+'\n')
(R/'minimum-parameter-repair.md').write_text('''# Minimum parameter repair

No numerical production repair is authorized. The first blocker is proof infrastructure: certify the floating `embeddingLargestCoeff` acceptance predicate, a sharp m=21845 embedding/encoding conversion, and deterministic rounding bounds. Then instantiate the existing 3-digit schedule under those constants.

After—not before—that closure, the only permitted finite comparisons are:

- **A — fixed public mod-switch schedule:** prove each rounding contribution and semantic scale.
- **B — key-switch digits:** compare a small, declared set of digit counts with the exact RLWE security estimate and all 35-matrix error terms.
- **C — added ciphertext modulus:** quantify the extra final-Q bits and rerun the RLWE estimate.
- **D — restricted input error:** state the honest-encryption acceptance probability rather than silently shrinking the witness set.
- **E — larger ring:** report changed SIMD capacity and proof-system migration cost.

Current evidence cannot rank A–E numerically. Increasing Q alone would only mask an unproved bound, so it is not called a repair.\n''')
(R/'VERDICT.md').write_text('''# F1 verdict

**UNVERIFIED.** F1 recovered the real chain, 3-digit/35-matrix key-switch structure, sampler code path and `intFactor` rules, and it gives a deterministic theorem conditional on `G_setup`. However, the actual bounded samplers and associated embedding checks use non-certified floating computations, so no valid 2^-40 through 2^-128 setup tail is available. The only general analytic canonical-to-coefficient conversion recovered here is finite but vacuous. No counterexample is asserted; no production parameter repair or Gate 1 migration is authorized.\n''')
print('F1 artifacts generated')
