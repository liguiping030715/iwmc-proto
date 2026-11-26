# CertBGV — Stage 5 certificate / fixed-schedule snapshot

Source snapshot: `iwmc-stage5-*` certificate chain, captured 2026-11-26.
Branch: `research/certbgv`.

## Status

**UNVERIFIED / BLOCKED.** This branch groups the Stage 5 certificate and fixed-
schedule research artifacts. It does not promote any result to production.
Subdirectory `VERDICT.md` files are authoritative; this README is only a map.

| Subdirectory | Source | Status summary |
|---|---|---|
| `f1-setup/` | `iwmc-stage5-fhe01-r1-f1` | **UNVERIFIED**; floating sampler bounds and setup tail are not certified |
| `f1-trace/` | `iwmc-stage5-fhe01-r1-f1-cert` | BASIS-CONVERSION **PROVED**; TRACE-CERTIFICATE **IMPLEMENTED**; SETUP **CERTIFIED-CONDITIONAL**; OUTPUT-PHASE / ORDINARY **UNVERIFIED** |
| `f1-cert-num/` | `iwmc-stage5-fhe01-r1-cert-num` | CERTIFIED-SETUP **CERTIFIED-CONDITIONAL**; MINIMAL-EVALUATION-KEYS **PASS**; TRACE-EXACT-LEDGER **PASS**; UNIVERSAL-PHASE / ORDINARY **UNVERIFIED**; final **UNVERIFIED** |
| `iwmc-fixed/` | `iwmc-stage5-fixed` | PLAINTEXT-LIFT **PROVED**; ENCRYPTION-RELATION **CONDITIONAL**; FIXED-Q / FIXED-LEVEL / UNIVERSAL-NOISE / ORDINARY-CORRECTNESS / PERFORMANCE **UNVERIFIED**; SCHEDULE **BACKEND-BLOCKED**; FREEZE-INTEGRITY **PASS** |
| `s51/`, `s51-r1/` | `iwmc-stage5-s51*` | S5.1 **BLOCKED**; R1 has a proved shift lemma but CANONICAL-NOISE / PUBLIC-CERT / LEGAL-BOUNDARY **UNVERIFIED/BLOCKED** |
| `baseline-fhe01/` | `iwmc-stage5-fhe01` | **BLOCKED**: frozen Group-B weights yield 66 joint states / 38 reachable S values, not 861/158; no p=193 HElib comparison was run on mismatched functionality |

## Key point

The F1-CERT-NUM chain has a real `p=193` discovery context (`m=21845`,
`phi(m)=16384`, `r=1`, 1024 slots), but that context is **not** a migrated
production Group-B chain. `F1-CERT-NUM` does not close ordinary correctness:
the universal encoder-lift and fixed scheduling/rounding proof needed to
instantiate `A_out` remain absent. IWMC-FIXED records the backend blocker as
stock high-level HElib scheduling rather than an explicit-prime-set multiply/round
backend.

## Contents and exclusions

Proof documents, JSON/CSV evidence, Python/C++ source and historical harness
scripts are included. Build directories (`build/`, `encoding-build/`), compiled
probes, object files, static/shared libraries and private key/ciphertext/witness
binaries were excluded. Some harness scripts preserve absolute paths from the
original research environment; they are evidence scripts, not portable build
instructions. No GitHub credentials or secret keys are included.

## Redaction notice

Before publication, `f1-cert-num/setup-raw-traces.log` and
`setup-raw-traces.certified.log` were removed because they contained raw
`secret_key` and RLWE-error trace integers. `setup-certification-results.json`
was redacted to retain only tags, bit lengths, predeclared bounds, criteria and
acceptance flags. `f1-trace/trace-certificate-tests.json` contains public
unit-test vectors only, not a production witness. Re-running the setup harness
locally regenerates raw traces; do not commit them.
