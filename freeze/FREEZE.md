# IWMC freeze record — `v0.1.0`

Frozen on **2026-11-30** (Asia/Shanghai). This directory is the authoritative
record of what the repository contains at this freeze. It covers exactly four
refs and nothing else.

| branch | role | content commit | tag |
|---|---|---|---|
| `main` | Original IWMC protocol snapshot (Stage 1–4) | `74213d5f47ce6072f986a78e6b434b91de9b2cef` | `v0.1.0` |
| `research/jointpoly-d5` | JointPoly-D5 / p=193 arithmetic study | `79316098f4726274b0727b5a09bee68e80923971` | `research-jointpoly-d5-v0.1.0` |
| `research/certbgv` | CertBGV certificate and fixed-schedule audits | `a5bf626afa7b1773bcc47420d22a52b11865cc50` | `research-certbgv-v0.1.0` |
| `research/certbgv-kernel` | Fixed-arithmetic kernel, tiered D5, published baselines, Stage 6 interface | `996a23454e9b5b6146c4e76184847912e1c8d81f` | `research-certbgv-kernel-v0.1.0` |

`v0.1.0` is an annotated tag on the single commit that adds this `freeze/`
directory on top of `main`'s content commit `74213d5`. That commit changes no
file outside `freeze/`. Verify by hand:

```bash
git diff --stat 74213d5f47ce6072f986a78e6b434b91de9b2cef v0.1.0 -- . ':(exclude)freeze'
# expected output: empty
```

The three research tags point directly at the content commits above. The
branches themselves are deliberately left unpinned so that work can continue;
the tags, not the branch tips, are the frozen record.

## 1. Immutability

These four tags are frozen. **Do not amend, move, force-push over, or delete
them.** A correction — including a correction to a verdict, a path, or a
redaction — is published as a new version (`v0.1.1`, …) on a new commit. The
only exception is a demonstrated secret leak, which is handled by revoking the
secret first and then publishing a new version with a redaction note; history
is still not rewritten silently.

`freeze/SHA256SUMS.<ref>.txt` records every file in the ref's tree except
`freeze/`. Each line is `<sha256>  <path>`. The sums therefore stay valid for
the tagged trees and can be checked at any time with `freeze/verify_freeze.sh`.

## 2. Status at freeze

Every line below is copied from the module's own `VERDICT.md` / `README.md` at
the frozen commit. **This freeze does not upgrade, merge, or reinterpret any
verdict.** Where a module says `UNVERIFIED`, `BLOCKED`, `VACUOUS`, or
`NOT-RUN`, that is the state of this freeze.

### 2.1 `main` — original protocol

No Stage 5 claim ships on this branch. It carries the original IWMC sources
(`iwmc_he_core.hpp`, `iwmc_oracle.hpp`, `main_bench.cpp`, `cross_bench.cpp`,
the bridge programs), `third_party/` (submodule pins, LaZer patch, overlay),
and the Stage 4 gate programs under `stage4/`. Treat it as code and as the
dependency baseline, not as an experimental result.

### 2.2 `research/jointpoly-d5`

**FUNCTIONAL-PASS / SECURITY-BLOCKED.**

- HE-CONTEXT: **PASS** — `m=21845`, `phi(m)=16384`, `p=193`, `r=1`, 1024 SIMD slots.
- HE-CORRECTNESS: **PASS** — all 66 legal states pass direct encrypted statistics and complete ten-party trinary paths.
- ACTUAL-DAG: **PASS** — 20 joint products at depth 4, 30 total products at depth 5, explicit relinearization.
- Gate C algebra: **PASS** (D5 candidate).
- Gate D: equal-weight non-generalization documented.
- Gate E: **NOT RUN**. Gate F: **UNVERIFIED**.
- STRICT-NOISE: **PARAMETRIC-ONLY** — diagnostics are not upgraded to a worst-case theorem.
- ORDINARY-DECRYPTION: **UNVERIFIED**. FLOODING: **UNVERIFIED**.

Blocking requirement: a real `p=193` HElib operation ledger and a non-vacuous
`p=193` noise theorem.

### 2.3 `research/certbgv`

**UNVERIFIED / BLOCKED.**

| subdirectory | status |
|---|---|
| `f1-setup/` | **UNVERIFIED** — floating sampler bounds and setup tail not certified |
| `f1-trace/` | BASIS-CONVERSION **PROVED**; TRACE-CERTIFICATE **IMPLEMENTED**; SETUP **CERTIFIED-CONDITIONAL**; OUTPUT-PHASE / ORDINARY **UNVERIFIED** |
| `f1-cert-num/` | CERTIFIED-SETUP **CERTIFIED-CONDITIONAL**; MINIMAL-EVALUATION-KEYS **PASS**; TRACE-EXACT-LEDGER **PASS**; UNIVERSAL-PHASE / ORDINARY **UNVERIFIED**; final **UNVERIFIED** |
| `iwmc-fixed/` | PLAINTEXT-LIFT **PROVED**; ENCRYPTION-RELATION **CONDITIONAL**; FIXED-Q / FIXED-LEVEL / UNIVERSAL-NOISE / ORDINARY-CORRECTNESS / PERFORMANCE **UNVERIFIED**; SCHEDULE **BACKEND-BLOCKED**; FREEZE-INTEGRITY **PASS** |
| `s51/`, `s51-r1/` | S5.1 **BLOCKED**; R1 has a proved shift lemma but CANONICAL-NOISE / PUBLIC-CERT / LEGAL-BOUNDARY **UNVERIFIED/BLOCKED** |
| `baseline-fhe01/` | **BLOCKED** — frozen Group-B weights yield 66 joint states / 38 reachable S values, not 861/158 |

The F1-CERT-NUM context (`m=21845`, `phi(m)=16384`, `r=1`, 1024 slots) is a
**discovery** context, not a migrated production Group-B chain. Ordinary
correctness is not closed: the universal encoder-lift and fixed
scheduling/rounding proof needed to instantiate `A_out` remain absent.

**Redaction notice.** `f1-cert-num/setup-raw-traces.log` and
`setup-raw-traces.certified.log` were removed before publication because they
contained raw `secret_key` and RLWE-error trace integers.
`f1-cert-num/setup-certification-results.json` retains only tags, bit lengths,
predeclared bounds, criteria and acceptance flags (`trace_value: "REDACTED"`).
`f1-trace/trace-certificate-tests.json` contains public unit-test vectors only.
Re-running the setup harness locally regenerates raw traces; **do not commit
them.**

### 2.4 `research/certbgv-kernel`

This branch carries the fixed-arithmetic kernel chain, the tiered D5 study, the
published-baseline audit, and the Stage 6 interface study. It also contains
verbatim copies of `stage5/jointpoly-d5/` and `stage5/certbgv/`; those two
subtrees carry their own verdicts above and are not re-judged here.

**Kernel chain**

| module | frozen verdict |
|---|---|
| `certbgv-kernel/` | FIXED-TENSOR / FIXED-SQUARE / RAW-AGGREGATION / EXPLICIT-RELINEARIZATION **PROVED-CONDITIONAL** (algebraic path only); NUMERIC-BOUNDS **UNVERIFIED**; LAZY-AGGREGATION-VALUE **POSITIVE**; FREEZE-INTEGRITY **PASS** |
| `certbgv-kernel-02/` | FACTOR-INVARIANT **PROVED**; FIXED-MODUP / FIXED-MODDOWN / RELIN-NUMERIC **PROVED-CONDITIONAL**; FRESH-WITNESS **CERTIFIED-CONDITIONAL**; UNIVERSAL-L / UNIVERSAL-V **NON-VACUOUS** (conditional); LAZY-NUMERIC-VALUE **LIMITED** |
| `certbgv-kernel-03/` | FIXED-API **FAIL**; D5-DAG-INTEGRITY **PASS**; FIXED-Q-BUDGET **VACUOUS** (first failure `x4`); FIXED-LEVEL-BUDGET **UNVERIFIED**; FIXED-SCHEDULE-CONFORMANCE **FAIL**; FULL-D5-CORRECTNESS / UNIVERSAL / PERFORMANCE **UNVERIFIED** |
| `certbgv-kernel-03a/` | FIXED-API **PASS**; ORDINARY-MODDOWN / PER-LEVEL-DIGITS / PER-LEVEL-RELIN **PROVED-CONDITIONAL**; FACTOR-ALIGNMENT **PASS**; X4-BUDGET **NON-VACUOUS**; X4-EXECUTION **PASS** |
| `certbgv-kernel-03b/` | INHERITED-KERNEL **PASS**; DAG-INTEGRITY **PASS**; FACTOR-OPTIMIZATION **POSITIVE**; FIXED-LEVEL-SEARCH **NON-VACUOUS**; FULL-D5-UNIVERSAL **PROVED-CONDITIONAL**; SCHEDULE-CONFORMANCE **PASS**; FULL-D5-CORRECTNESS **PARTIAL**; FULL-D5-PERFORMANCE **UNVERIFIED** |
| `certbgv-kernel-04/` | INDEPENDENT-NUMERIC-CERTIFICATE **PASS**; CERTIFICATE-NEGATIVE-TESTS **PASS**; FINAL-ORDINARY-CORRECTNESS **PROVED-CONDITIONAL**; REAL-CORRECTNESS-MATRIX **PASS** (66 representatives, 32 random 1024-slot batches); STOCK/EAGER/LAZY-PERFORMANCE **NOT-RUN** |

k03 is retained because it is the truthful record of a conservative-bound
failure; k03a and k03b supersede it on the specific points they re-establish.
The final kernel-04 position is: arithmetic core frozen, no threshold or
flooding conclusion implied.

**Tiered study**

| module | frozen verdict |
|---|---|
| `tiered-jointpoly-01/` | TIERED-DEGREE-THEOREM **PROVED**; REPRESENTATION-SEPARATION **PROVED** (frozen instance); RAW-INPUT-DEPTH-OPTIMALITY **PROVED** (degree 20 / depth 5); LOW-RANK-FEASIBILITY **PASS** algebraically; MULTIPLICATION-EFFICIENCY **UNVERIFIED**; HE-CORRECTNESS / PERFORMANCE / CERTBGV-UNIVERSAL **NOT-RUN**; MALICIOUS-SECURITY-READINESS **BLOCKED** |
| `tiered-jointpoly-02/` | DAG-39-INTEGRITY **PASS**; HE-CORRECTNESS (stock, single-key) **PASS**; LAZY-RELIN-COMPATIBILITY **NOT RUN**; CERTBGV-UNIVERSAL **NOT ESTABLISHED**. The deliberately fixed-top prototype fails with `Decrypting with too much noise`; this is a negative result for that schedule only |
| `tiered-jointpoly-03/` | NUMERIC-INTEGRITY **PASS**; INDEPENDENT-PROPAGATION **PASS**; FIXED-SCHEDULE-FEASIBILITY **FAIL (bounded search)**; PHASE-AWARE-CIRCUIT-FEASIBILITY **UNVERIFIED**; FULL-INPUT-AGGREGATION / EAGER / LAZY **PASS** (59,049 raw ternary inputs); ACTUAL-OPERATION-LEDGER **PASS**; TIERED-CERTBGV-UNIVERSAL **VACUOUS**; MATCHED-PERFORMANCE **NOT-RUN** |
| `tiered-jointpoly-04/` | PHASE-AWARE-CIRCUIT-FEASIBILITY **LIMITED / NO CERTIFIED CANDIDATE**; CERTIFICATE-RECOVERY **FAIL**; INTERNAL-MATCHED-PERFORMANCE **PASS (correctness-tested only)** — medians Stock-Eager 6452.010 ms, Fixed-Eager 5551.255 ms, Fixed-Lazy 4898.620 ms; IWMC-MSB-ADVANTAGE **UNVERIFIED**; GLOBAL-WEIGHTED-ADVANTAGE **UNVERIFIED**; FINAL-ARITHMETIC-ROUTE **PAUSE-TIERED-CERTBGV-AS-MAIN-PROTOCOL** |

**Baselines, selection, repairs, Stage 6**

| module | frozen verdict |
|---|---|
| `published-baselines-01/` | Plan and publication audit only. **No verdict file** — not a result |
| `published-baselines-02/` | IZ21-NATIVE **REPARAMETERIZED** (functional only); IZ21-ADAPTED / MMN23-ADAPTED / MMNFN24-ADAPTED **UNVERIFIED**; RANGE-OPTIMIZED-SEPARATE **PASS** at plaintext level; D5-DEPTH-ADVANTAGE **POSITIVE**; D5-MULTIPLICATION-ADVANTAGE / D5-PERFORMANCE-ADVANTAGE **UNVERIFIED**; PUBLISHED-BASELINE-FAIRNESS **LIMITED** |
| `final-arithmetic-selection-01/` | **BLOCKED** — Global-Weighted-JointPoly and Range-Optimized-Separate lack actual HElib implementations and matched data; no route selected |
| `generalized-depth-optimality-01/` | D5-RAW-INPUT-DEPTH-OPTIMALITY **PROVED** for the K=10, p=193 instance; GENERAL-DEGREE-THEOREM **PROVED**; GENERAL-DEPTH-ACHIEVABILITY / MULTIPLICATION-EFFICIENCY / PUBLISHED-METHOD-ADVANTAGE / WEIGHTED-GENERALIZATION **UNVERIFIED** |
| `iwmc-repair-01-h8/` | **BLOCKED** — H8-DETERMINISTIC-BINDING / STANDARD-ASSUMPTION-REDUCTION / ADAPTIVE-SOUNDNESS / REPAIRED-GATE1-SOUNDNESS **UNVERIFIED**; a toy projection kernel exists, no frozen-protocol counterexample |
| `iwmc-repair-02-exact-rns/` | EXACT-RELATION-EQUIVALENCE / SHARED-WITNESS-BINDING / RING-CONVERSION-SOUNDNESS **PROVED-CONDITIONAL**; PROOF-KNOWLEDGE-SOUNDNESS **UNVERIFIED**; **BLOCKED_ON_PARAMETER_REGENERATION_AND_KNOWLEDGE_PROOF** |
| `stage6/threshold-feasibility-01/` | IDEAL-FUNCTIONALITY **PROVED as a specification**; THRESHOLD-CORRECTNESS **CONDITIONAL**; FLOODING-FEASIBILITY **PARAMETRIC-ONLY**; PRIVACY-PROOF / MALICIOUS-SECURITY **UNRESOLVED**; PURE-FHE-READINESS **BLOCKED** |
| `stage6/concrete-threshold-protocol-01/` | STAGE6A-NUMERIC-INTEGRITY **CORRECTED** — λ=80 same-unit capacity ≈ 2^76.746, not 2^106.7; DISTRIBUTED-SETUP-COMPATIBILITY **CONDITIONAL INTERFACE ONLY**; CONCRETE-PRIVACY-PROOF **UNVERIFIED**; DECRYPTION-CORRECTNESS **CONDITIONAL**; OUTPUT-AUTHORIZATION **SPECIFIED, NOT IMPLEMENTED**; PURE-FHE-READINESS **BLOCKED** |

## 3. Dependencies (pinned)

| component | source | pin | licence | integration |
|---|---|---|---|---|
| HElib | `https://github.com/homenc/HElib` | `v2.3.0` = `3e337a66a91a92d49de6a9505340826b0eb71081` | Apache-2.0 | git submodule + local install prefix |
| LaZer | `https://github.com/lazer-crypto/lazer` | `10eafeca4cd53ff4fc54193dce904dbd0026fefd` | MIT | git submodule + patch + overlay |
| labrador (nested) | `https://github.com/lattice-dogs/labrador` | `8b6626b26afd4c0162ddd089759d21d3d51bfbdf` | — | nested LaZer submodule, SSH URL rewritten to HTTPS by `scripts/bootstrap_deps.sh` |

Local LaZer delta, hashed:

| artefact | SHA-256 |
|---|---|
| `third_party/patches/lazer-iwmc.patch` | `ac030e361fb9865c24d0ac10a78d0f1e2c6d7a79a26074d023a892de40f9ba5c` |
| `third_party/lazer-overlay/src/iwmc-proofio.inc` | `f199b7f6e481c3aafa0ddb570c0d8d203abc1147267127a159040a1e127183aa` |
| `third_party/lazer-overlay/src/iwmc-selector.inc` | `197a9fb2bba79d9406bd617b357505e2e81b7428424a1b7317465cda2b579361` |

`freeze/freeze-manifest.json` carries the same pins in machine-readable form.

## 4. Deliberately excluded

- Build directories (`build/`, `*-build/`, `encoding-build/`) and compiled probes.
- Object files, static/shared libraries.
- Secret keys, private witnesses, ciphertext fixtures, and every `*.bin` research artefact.
- Raw `secret_key` / RLWE-error trace integers (see §2.3).
- Credentials, tokens, and shell history.
- `iwmc-proof-targets/` and `iwmc-bridge/` were **not** imported: they hold
  large cipher/witness binaries and no ablation verdict, so they cannot satisfy
  the exclusion rules above and no `research/proof-ablation` branch exists.
- Backup files (`*.bak`).

## 5. Known gaps at freeze

1. `stage5/published-baselines-02/source/persistent-base.cpp` and
   `persistent-benchmark-harness.cpp` are retained as **unfinished** sources.
   They have no build target and the harness includes a `comparator.h` that is
   not distributed here. No verdict depends on them.
2. Some harness scripts preserve absolute paths from the original research
   machine (`/home/liguiping/...`). They are evidence scripts, not portable
   build instructions; adjust paths for a local checkout.
3. Reproduction still needs a local HElib install matching
   `THIRD_PARTY.md`; `CMakeLists.txt` keeps the original absolute prefixes.
4. No threshold, flooding, malicious-security, or distributional setup claim is
   made anywhere in this repository.

## 6. How to verify this freeze

```bash
git clone https://github.com/liguiping030715/iwmc-proto.git
cd iwmc-proto
bash freeze/verify_freeze.sh
```

The script checks, without network access:

1. every tag exists and is annotated;
2. each tag resolves to the commit recorded in `freeze/freeze-manifest.json`;
3. each ref's tree matches its `freeze/SHA256SUMS.<ref>.txt` line by line;
4. `git diff --stat <content-commit> <tag> -- . ':(exclude)freeze'` is empty
   for `main`;
5. `freeze/freeze-manifest.json` still hashes to the value recorded in
   `freeze/FREEZE.sha256`.

Rebuild the dependency tree (network required) with:

```bash
bash scripts/bootstrap_deps.sh
```

## 7. Version history

| version | date | note |
|---|---|---|
| `v0.1.0` | 2026-11-30 | First freeze: `main` + three `research/*` branches, SHA-256 inventory, machine-readable manifest |
