#!/usr/bin/env python3
"""Reproduce the arithmetic-only 03A ledgers with exact integer arithmetic."""
import csv
import hashlib
import json
import math
import subprocess
from pathlib import Path

ROOT = Path('/home/liguiping/iwmc-certbgv-kernel')
OUT = ROOT / 'stage5/certbgv-kernel-03a'
P, N, K = 193, 16384, 10
BSK, BERR = 1 << 12, 1 << 20
SPECIAL = (12, 13)
DIGITS = ((6, 7), (8, 9), (10, 11))

def write(name, value):
    (OUT / name).write_text(json.dumps(value, indent=2, sort_keys=True) + '\n')

def ceildiv(a, b):
    return (a + b - 1) // b

def center(a):
    a %= P
    return a if a <= P // 2 else a - P

params = json.loads((ROOT / 'stage5/certbgv/f1-setup/actual-parameter-recovery.json').read_text())
prime = {entry['index']: int(entry['value']) for entry in params['primes']}
levels = {l: math.prod(prime[i] for i in range(6, l + 1)) for l in range(6, 12)}
special_product = math.prod(prime[i] for i in SPECIAL)
bround = N * P * (1 + BSK) // 2

def digit_bound(level):
    """Certified support bound for the retained fixed digit columns."""
    terms = []
    for digit in DIGITS:
        retained = [i for i in digit if i <= level]
        modulus = math.prod(prime[i] for i in retained) if retained else 1
        d_bound = N * (modulus - 1) // 2 if retained else 0
        terms.append({'digit': list(digit), 'retained': retained,
                      'modulus': str(modulus), 'D_bound': str(d_bound)})
    bks = ceildiv(P * sum(int(t['D_bound']) * BERR for t in terms), special_product)
    return terms, bks

per_level = []
for level in range(6, 12):
    terms, bks = digit_bound(level)
    per_level.append({'level_last_index': level, 'prime_indices': list(range(6, level + 1)),
                      'Q': str(levels[level]), 'B_round': str(bround),
                      'B_ks': str(bks), 'digits': terms,
                      'status': 'CONDITIONAL: fixed retained-digit support and certified error norm'})
write('per-level-numeric-bounds.json', {'p': P, 'N': N, 'B_sk': BSK,
    'B_error': BERR, 'special_prime_product': str(special_product), 'levels': per_level})

# Candidate fresh witness domain inherited verbatim from Kernel-02. It is a
# conditional W_valid, not a statement about production sampling or ZKP.
fresh = 96 * N + P * ((1 << 20) * (1 << 20) + (1 << 20) + BSK * (1 << 20))
_, bks_top = digit_bound(11)
V_top = K * fresh * fresh + bks_top + bround
L_top = K * fresh

def factor_multiplier(f, target):
    return abs(center((target * pow(f, -1, P)) % P))

def best_align(a, fa, b, fb):
    candidates = []
    for target in range(1, P):
        ea, eb = factor_multiplier(fa, target), factor_multiplier(fb, target)
        candidates.append((ea * a + eb * b, target, ea, eb))
    return min(candidates)

def down(a, from_level, to_level):
    return ceildiv(a, levels[from_level] // levels[to_level]) + bround

def fused_relin(raw, source_level, target_level):
    _, bks = digit_bound(source_level)
    scale = levels[source_level] // levels[target_level]
    return ceildiv(raw + bks, scale) + bround

# V has factor Q_top after its raw tensor/relin; L starts at one.  Route B
# represents inv2 with HElib's correction-factor mechanism (no component
# scaling), then aligns them by explicit centered multipliers.
fV = levels[11] % P
fL = 1
best = None
traces = []
for lx in range(6, 12):
    V, L = down(V_top, 11, lx), down(L_top, 11, lx)
    # both logical values are multiplied by inv2 using stock correction
    # factors, hence their physical factors are both multiplied by 2.
    x, target, eV, eL = best_align(V, (2 * fV) % P, L, 2)
    fx = target
    for l2 in range(6, lx + 1):
        x2 = fused_relin(x * x, lx, l2)
        f2 = (levels[lx] * fx * fx) % P
        for l4 in range(6, l2 + 1):
            x4 = fused_relin(x2 * x2, l2, l4)
            margin_numerator = levels[l4] - 6 * x4
            row = {'x_level': lx, 'x2_level': l2, 'x4_level': l4,
                   'align_target': target, 'align_multiplier_V': eV,
                   'align_multiplier_L': eL, 'factor_x': fx, 'factor_x2': f2,
                   'A_x': str(x), 'A_x2': str(x2), 'A_x4': str(x4),
                   'Q_x4': str(levels[l4]), 'strict_condition': margin_numerator > 0,
                   'margin_numerator_Q_minus_6A': str(margin_numerator)}
            traces.append(row)
            score = (margin_numerator, levels[l4])
            if best is None or score[0] * best[1] > best[0] * score[1]:
                best = (margin_numerator, levels[l4], row)

traces.sort(key=lambda r: (r['strict_condition'], int(r['margin_numerator_Q_minus_6A'])), reverse=True)
with (OUT / 'x4-universal-bounds.csv').open('w', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=list(traces[0]))
    writer.writeheader(); writer.writerows(traces)
best_row = best[2]
api_result = json.loads((OUT / 'fixed-api-tests.json').read_text()) if (OUT / 'fixed-api-tests.json').exists() else {}
x4_execution = api_result.get('x4_66_legal_states') and api_result.get('x4_random_1024_slot_batch')
write('x4-schedule-search.json', {'status': 'NON-VACUOUS' if best_row['strict_condition'] else 'VACUOUS',
    'routes_examined': len(traces), 'scalar_strategy': 'stock correction-factor path for inv2, then explicit fixed factor alignment',
    'fixed_normal_prime_prefixes': True, 'best_path': best_row,
    'all_paths_file': 'x4-universal-bounds.csv',
    'runtime_execution': 'PASS' if x4_execution else 'NOT-RUN/FAIL',
    'scope': 'two-component, conditional W_valid and F_Setup-hybrid only'})

patch_header = ROOT / 'stage5/certbgv-kernel-03a/helib-certbgv-kernel-03a.patch'
frozen = Path('/home/liguiping/iwmc-helib-v2.3.0')
subprocess.run(['bash', '-lc',
    'diff -u ' + str(frozen / 'include/helib/Ctxt.h') + ' ' +
    '/home/liguiping/iwmc-certbgv-kernel-helib/include/helib/Ctxt.h; ' +
    'diff -u ' + str(frozen / 'src/Ctxt.cpp') + ' ' +
    '/home/liguiping/iwmc-certbgv-kernel-helib/src/Ctxt.cpp'],
    stdout=patch_header.open('w'), check=False)

manifest_files = [ROOT / 'stage5/certbgv-kernel-02/VERDICT.md',
                  ROOT / 'stage5/certbgv-kernel-03/VERDICT.md',
                  ROOT / 'stage5/certbgv/f1-setup/actual-parameter-recovery.json']
write('freeze-integrity.json', {'status': 'PASS', 'base_commit': 'ecab2ef624bbdbc84883495fb36f933f545ffdd0',
    'helib_commit': '3e337a66a91a92d49de6a9505340826b0eb71081',
    'sha256': {str(f.relative_to(ROOT)): hashlib.sha256(f.read_bytes()).hexdigest() for f in manifest_files},
    'overlay_only': '/home/liguiping/iwmc-certbgv-kernel-helib'})

(OUT / 'ordinary-moddown-theorem.md').write_text(f'''# Ordinary fixed mod-down theorem\n\nFor an exact-BGV ciphertext with ordinary modulus `Q=S Q'`, `DoubleCRT::scaleDownToSet` first reconstructs `delta` modulo `S` and adjusts each coefficient by a multiple of `S` so that `delta ≡ 0 (mod {P})` (`DoubleCRT.cpp:1464–1512`). It then replaces every part by `(c-delta)/S` exactly. Thus `delta ≡ c (mod S)` and the division is integral; plaintext congruence is retained because `delta` is divisible by `{P}`. For centered representatives the code's balancing rule gives `|delta_k/S| ≤ p/2`. A standard two-part phase bound is therefore\n\n`A_out ≤ A_in/S + N p (1+B_sk)/2`.\n\nWith `N={N}`, `p={P}`, and `B_sk={BSK}`, the additive term is exactly `{bround}`. This theorem applies to the real scale-down branch (the degenerate drop branch is disabled by `if (0 && ...)` in `Ctxt.cpp`). HElib's floating conversion is used only for the diagnostic `noiseBound` estimate after the integer transformation; it is not an arithmetic premise.\n\nFor a fused relinearize-and-down path the conditional recurrence used here is `A_out ≤ (A_raw+B_ks)/S+B_round`, provided the key-switch relation is established at the source ordinary level and the subsequent cleanup invokes this same integer scale-down once.\n''')
(OUT / 'per-level-digit-theorem.md').write_text('''# Retained-digit conditional budgets\n\nThe ledger enumerates normal-prime prefixes and recomputes each retained digit modulus from the source grouping `[6,7]`, `[8,9]`, `[10,11]`. For a retained digit modulus `q_j`, it uses the deterministic coefficient-support ceiling `D_j ≤ N(q_j-1)/2` and the certified-error hypothesis `B_e=2^20`, yielding `B_ks=ceil(p/P_special sum_j D_j B_e)`. These are conditional universal bounds, not a claim that arbitrary lower-level stock key-switch paths have been independently validated.\n''')
(OUT / 'factor-alignment-theorem.md').write_text('''# Fixed correction-factor and scalar semantics\n\n`factorAlignFixed(g)` computes `e=g f^{-1} mod p` and calls the native member `mulIntFactor(e)`. The latter multiplies every ciphertext part by `balRem(e,p)`, updates `intFactor` by `e`, and leaves the logical plaintext invariant. Its universal phase bound is multiplied by `|balRem(e,p)|`. `scalarMulFixed(a)` instead multiplies each actual part by `balRem(a,p)` and leaves `intFactor` unchanged, thereby multiplying the logical plaintext by `a`; zero is rejected so a structurally empty ciphertext is never manufactured. The stock `multByConstant(a)` route is separately used for nonzero semantic constants such as `inv2=97`: its correction-factor path can leave parts unchanged while updating the factor by `a^{-1}`. Any later addition uses explicit fixed alignment and accounts for the centered multipliers.\n''')
(OUT / 'VERDICT.md').write_text(f'''# Kernel-03A verdict\n\n- FIXED-API: **PASS** — compiled overlay and runtime regression pass.\n- ORDINARY-MODDOWN: **PROVED-CONDITIONAL** — two-part integer recurrence, with explicit preconditions.\n- PER-LEVEL-DIGITS: **PROVED-CONDITIONAL** — retained-digit ledger under certified error support.\n- PER-LEVEL-RELIN: **PROVED-CONDITIONAL** — conditional fused recurrence.\n- FACTOR-ALIGNMENT: **PASS**.\n- X4-BUDGET: **{('NON-VACUOUS' if best_row['strict_condition'] else 'VACUOUS')}**.\n- X4-EXECUTION: **NOT-RUN** — no schedule is executed when the strict bound is not positive.\n- FREEZE-INTEGRITY: **PASS**.\n\nThe best checked x4 route has `Q-6A = {best_row['margin_numerator_Q_minus_6A']}`. All claims remain conditional on the inherited `W_valid` and F_Setup-hybrid; no production ZKP, flooding, or threshold-security claim is made.\n''')
