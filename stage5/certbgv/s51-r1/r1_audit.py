#!/usr/bin/env python3
import hashlib,json,math
from pathlib import Path
R=Path('/home/liguiping/iwmc-stage5-s51-r1'); P=Path('/home/liguiping/iwmc-stage4-p2-v4/helib-threshold-demo/source/p2_real_threshold.cpp')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def w(n,s): (R/n).write_text(s)
def main():
 R.mkdir(exist_ok=True)
 frozen=[P,Path('/home/liguiping/iwmc-stage5-s51/VERDICT.md'),Path('/home/liguiping/iwmc-stage4-p2-v4/threshold-smudging-demo.json'),Path('/home/liguiping/iwmc-stage4-p18-gate1/gate1-v3-cross-audit.json')]
 (R/'freeze-manifest.json').write_text(json.dumps({'files':[{'path':str(p),'sha256':sha(p)} for p in frozen]},indent=2)+'\n')
 w('actual-flooding-distribution.md','# Actual flooding distribution\nP2.3 diagnostic source lines 228–239 samples every coefficient independently as `RandomBnd(2B+1)-B`, hence exactly uniform on integers [-B,B], conditional on the NTL RNG semantics. B_sm=2^sm_bits is a coefficient half-width, not a Gaussian standard deviation, l2 bound, or HElib noiseBound. Each share adds t_out*e_j. This is an isolated diagnostic harness, not an authenticated production VDec sampler.\n')
 w('shift-distance-lemma.md','# Exact shift-distance lemma\nFor independent U_j uniform on [-B,B], overlap with U+delta is `prod_j max(0,1-|delta_j|/(2B+1))`; hence TV equals one minus this product. Consequently TV <= min(1, ||delta||_1/(2B+1)) <= min(1,N||delta||_infty/(2B+1)). The bound requires one honest, independently sampled, unknown share. Union bound over sessions multiplies the single-session TV.\n')
 # Reverse budget: Bmin satisfies N*F/(2B)<=2^-lambda; correctness has Bmax from Q/(2tK).
 Qbits=167.75067110778633; N=16384; K=10; phase=96; t=2
 rows=[]
 for lam in (40,64,80):
  bmin=math.ceil(math.log2(N)+phase+lam-1)
  bmax=math.floor(Qbits-1-math.log2(t)-math.log2(K))
  rows.append({'lambda':lam,'min_smudge_bits_for_F_2^96':bmin,'max_smudge_bits_correctness':bmax,'feasible':bmin<=bmax})
 (R/'reverse-noise-budget.json').write_text(json.dumps({'formula':'Bmin >= N*F*2^(lambda-1); Bmax < Q/(2*t*K)','assumed_F_bits':phase,'rows':rows,'warning':'F=2^96 is an instance envelope, not a universal theorem'},indent=2)+'\n')
 w('canonical-norm-theorem.md','# Canonical norm result\nUNVERIFIED. Frozen artifacts do not provide an audited odd-cyclotomic coefficient-to-canonical-embedding conversion, evaluation-key error distribution, key-switch decomposition/rounding trace, or an all-admissible-input divideByP recurrence. Therefore no non-vacuous canonical-embedding output bound is claimed.\n')
 w('per-node-noise-bound.csv','node,bound,status\ninput,fresh 2^40.56 conditional,conditional\nsquare/relinearize,missing evaluation-key/rounding bound,unverified\nMSB divideByP chain,missing recurrence,unverified\noutput,2^96 instance envelope only,unverified\n')
 w('noise-inflation-root-cause.md','The decisive unclosed terms are repeated multiplication/relinearization and divideByP/modulus-switch rounding in the MSB chains. HElib noiseBound and finite traces are not adversarial deterministic certificates.\n')
 w('public-noise-certificate.md','UNVERIFIED. A public ciphertext/evaluation-key-only bound still needs secret-key and evaluation-key norm theorems and exact key-switch/modulus-switch bounds. No such certificate is constructed from the frozen evidence.\n')
 w('certificate-leakage-audit.md','No production certificate or abort rule is proposed; therefore no new leakage claim is made. A future input-dependent abort requires a new ideal functionality and simulation proof.\n')
 for n in ('accepted-boundary-witness.json','accepted-boundary-verification.json'):(R/n).write_text(json.dumps({'status':'BLOCKED','reason':'No isolated production-prover construction path was found that can bind a near-l2-bound BGV witness to the frozen statement and verify_v3 without modifying frozen artifacts. Diagnostic post-encryption injections are excluded.'},indent=2)+'\n')
 (R/'joint-feasibility.json').write_text(json.dumps({'status':'UNVERIFIED','routes':{'A':'blocked: no non-vacuous output bound','B':'parameterized only; requires output F','C':'unverified public certificate','D':'candidate only; any Q/ring change requires HE-security and Gate revalidation'}},indent=2)+'\n')
 w('minimum-repair-analysis.md','# Minimum repair analysis\nFirst supply an all-admissible-input canonical-noise recurrence including evaluation-key, key-switch, rounding and divideByP terms. Then use the reverse budget to choose flooding width and final Q jointly, re-estimate HE security, and repeat applicable Gates. Do not change production parameters before those steps.\n')
 w('reproduce-r1.sh','#!/usr/bin/env bash\nset -euo pipefail\npython3 /home/liguiping/iwmc-stage5-s51-r1/r1_audit.py\nexit 1\n')
 w('VERDICT.md','# S5.1-R1 verdict\n- FLOODING-DISTRIBUTION: DETERMINED (diagnostic harness only)\n- STATISTICAL-SHIFT-LEMMA: PROVED\n- CANONICAL-NOISE-BOUND: UNVERIFIED\n- PUBLIC-NOISE-CERTIFICATE: UNVERIFIED\n- LEGAL-BOUNDARY-ZKP: BLOCKED\n- JOINT-FEASIBILITY: UNVERIFIED\n\n## R1-BLOCKED\nThe uniform-shift lemma and reverse budget are valid conditional tools, but the essential output-noise theorem and a production-ZKP accepted boundary construction are absent.\n')
if __name__=='__main__':main()
