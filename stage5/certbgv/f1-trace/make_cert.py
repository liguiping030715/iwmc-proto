#!/usr/bin/env python3
import csv,json,hashlib,math
from pathlib import Path
R=Path('/home/liguiping/iwmc-stage5-fhe01-r1-f1-cert'); F1=Path('/home/liguiping/iwmc-stage5-fhe01-r1-f1'); E=Path('/home/liguiping/iwmc-stage5-fhe01-r1')
tests=json.loads((R/'trace-certificate-tests.json').read_text())
manifest={str(x):hashlib.sha256(x.read_bytes()).hexdigest() for x in [Path('/home/liguiping/iwmc-helib-v2.3.0/src/internal_symbols.h'),Path('/home/liguiping/iwmc-helib-v2.3.0/src/keys.cpp'),Path('/home/liguiping/iwmc-helib-v2.3.0/src/powerful.cpp'),Path('/home/liguiping/iwmc-helib-v2.3.0/src/PAlgebra.cpp'),E/'actual-operation-ledger.csv']}
(R/'freeze-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
(R/'actual-decryption-basis.md').write_text('''# Actual decryption basis

`src/internal_symbols.h:17` fixes `DECRYPT_ON_PWFL_BASIS = true`.  The E0 context has non-power-of-two `m=21845`; therefore `src/keys.cpp:1387–1401` calls `PowerfulDCRT::dcrtToPowerful` and `powerfulToZZX` before plaintext reduction.  `src/Ctxt.cpp:121–124` likewise selects `PAlgebra::getNormBnd()` for this path.  This establishes applicability only to the final decryption-basis conversion.  Ciphertext multiplication, digit decomposition, switching and mod-down remain governed by their own standard-basis/rounding relations.\n''')
(R/'powerful-basis-theorem.md').write_text('''# Powerful-basis conversion theorem

For `m=5*17*257`, the HElib/Halevi–Shoup powerful-basis conversion factor is `D_m=prod_{l|m} 2/(l tan(pi/(2l)))`.  Since `tan(x)>x` for `0<x<pi/2`, each factor is strictly below `4/pi`.  Hence `D_m<(4/pi)^3<(4/3)^3=64/27<3`; set the rational safe bound `D=3`.

The source implementation mirrors this formula with `2*cotan(pi/(2u))/u` in `src/PAlgebra.cpp:521–527`, but this certificate deliberately uses the rational upper bound rather than that floating value.  Therefore final powerful-basis coefficient magnitude is at most `3||f||_can,infty`.  This replacement is not applied to operations that do not enter the final decryption conversion.\n''')
(R/'norm-constant-replacement.json').write_text(json.dumps({'m':21845,'factorization':[5,17,257],'D_m_formula':'product 2/(l*tan(pi/(2l)))','strict_chain':'D_m < (4/pi)^3 < 64/27 < 3','safe_rational_D':3,'applies_to':'final PowerfulDCRT decryption conversion only','does_not_apply_to':['standard polynomial digit decomposition','key-switch error','mod-down rounding','intermediate ciphertext arithmetic']},indent=2)+'\n')
audit='''# Setup certification audit

The exact trace backend computes `T_k=Tr((f fbar)^k)` by NTL big-integer ring multiplication modulo `Phi_m` and the exact Ramanujan formula `Tr(sum a_i X^i)=sum a_i c_m(i)`. It does not use FFT. For every certified candidate, `max_sigma |sigma(f)|^(2k) <= T_k`; thus `T_k <= B^(2k)` certifies canonical infinity norm at most B.

F1 recovered 35 switching matrices with 3 RLWE columns each, hence 105 evaluation-key errors. Existing generated keys cannot be retrospectively certified: those errors are hidden inside public key-switch relations. The isolated diagnostic samples exactly the original HElib bounded sampler and certifies the resulting candidate before RNS use. Enforcing this for fresh secret/public/evaluation-key material constitutes an additional rejection filter and therefore a `F_setup`-hybrid / conditional honest-key model. Its acceptance probability and distributional RLWE impact are not proven here. No key or error polynomial is emitted.\n'''
(R/'setup-certification-audit.md').write_text(audit)
rows=list(csv.DictReader((E/'per-node-noise-trace.csv').open()))
with (R/'certified-phase-bounds.csv').open('w',newline='') as out:
 w=csv.writer(out);w.writerow(['node','depth','primeSet_size','log2Q','basis_factor_at_final_decrypt','strict_phase_bound','status'])
 for z in rows:
  final=z['node']=='joint_output';w.writerow([z['node'],z['depth'],z['prime_count'],z['log2Q'],3 if final else 'not-applied','A(node; B_sk,B_pk,B_evk,encoding,rounding)','UNINSTANTIATED: certified candidate bounds are available but actual setup errors/rounding terms are not fully instrumented'])
feas={'BASIS-CONVERSION':'PROVED','TRACE-CERTIFICATE':'IMPLEMENTED','SETUP':'CERTIFIED-CONDITIONAL','OUTPUT-PHASE':'UNVERIFIED','ORDINARY-CORRECTNESS':'UNVERIFIED','final_Q_note':'Observed 422.994-bit primeSet [6..13] includes the two special primes because the E0 harness traces immediately after relinearization; production correctness must use the final cleaned/decryption prime set of its fixed schedule.','kappa_final_decryption':3,'inequality':'3*A_out < Q_out/2','why_not_instantiated':'No certified record of every actual historical setup error, public encoding norm, digit bound and exact mod-down rounding contribution exists. Trace-certified diagnostic candidates do not fill those historical values.'}
(R/'ordinary-correctness-feasibility.json').write_text(json.dumps(feas,indent=2)+'\n')
(R/'VERDICT.md').write_text('''# F1-CERT verdict

- **BASIS-CONVERSION: PROVED.** Frozen HElib decrypts in the powerful basis for this m; the rational replacement factor is D=3.
- **TRACE-CERTIFICATE: IMPLEMENTED.** Exact-integer NTL/Ramanujan tests cover k=1,2,4,8,16 in a small ring and m=21845.
- **SETUP: CERTIFIED-CONDITIONAL.** The mechanism can reject uncertified fresh diagnostic candidates; it does not certify historical hidden setup errors or prove the induced setup distribution.
- **OUTPUT-PHASE: UNVERIFIED.** The remaining key-switch, encoding and mod-down terms are not numerically instantiated for all actual setup objects.
- **ORDINARY-CORRECTNESS: UNVERIFIED.** Consequently 3*A_out<Q_out/2 is not signed as a universal theorem.

No flooding conclusion, production change, Gate 1 migration, or polynomial change follows from this certificate.\n''')
