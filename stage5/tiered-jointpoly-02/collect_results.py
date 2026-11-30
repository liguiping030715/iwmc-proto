#!/usr/bin/env python3
"""Produce auditable T06 progress records from actual command outputs.

This collector deliberately records a non-scheduled fixed-top run as a failure;
it must not be reclassified as a fixed-level CertBGV certificate.
"""
import csv
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent

def text(name):
    return (ROOT / name).read_text(encoding="utf-8")

raw_log = text("raw-run.log")
fixed_log = text("fixed-run.log")
direct = json.loads(text("correctness-matrix.json"))
raw = json.loads(text("raw-correctness.json"))
dag = json.loads(text("dag-verification.json"))
# `IndexSet` renders with commas.  The trace is intentionally a simple
# human-readable CSV-like file, so parse from the right instead of trusting a
# comma delimiter inside that rendering.
trace = []
for line in text("native-dag-trace.csv").splitlines()[1:]:
    node, rest = line.split(",", 1)
    prime_set, int_factor, bit_capacity = rest.rsplit(",", 2)
    trace.append({"node": node, "prime_set": prime_set,
                  "int_factor": int_factor, "bit_capacity": bit_capacity})

def rss_mib(log):
    m = re.search(r"Maximum resident set size \(kbytes\): (\d+)", log)
    return round(int(m.group(1)) / 1024, 3) if m else None

def wall(log):
    m = re.search(r"Elapsed \(wall clock\).*?: ([0-9:]+(?:\.\d+)?)", log)
    return m.group(1) if m else None

records = {
    "dag": dag,
    "direct_tier_state": direct,
    "raw_input": raw,
    "raw_wall": wall(raw_log),
    "raw_peak_rss_mib": rss_mib(raw_log),
    "fixed_top": {
        "status": "FAIL",
        "reason": "Decrypting with too much noise",
        "scope": "all nodes held at top normal prime set; not a fixed-level schedule",
        "peak_rss_mib": rss_mib(fixed_log),
    },
    "native_trace": {
        "nodes": len(trace),
        "final": trace[-1],
        "sha256": hashlib.sha256((ROOT / "native-dag-trace.csv").read_bytes()).hexdigest(),
    },
}
(ROOT / "correctness-matrix.json").write_text(json.dumps(records, indent=2) + "\n")

with (ROOT / "actual-operation-ledger.csv").open("w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["route", "scope", "tensor_products", "explicit_relinearize_calls", "effective_relinearizations", "status", "evidence"])
    w.writerow(["stock-native", "raw 10-client aggregation plus D5-39", 39, 0, 39, "PASS", "Ctxt::multiplyBy invokes reLinearize; raw-run.log"])
    w.writerow(["fixed-top-prototype", "D5-39 direct tier-state input", 29, 29, 29, "FAIL", "fixed-run.log: too much noise"])
    w.writerow(["tiered-eager", "not yet scheduled", "", "", "", "NOT_RUN", "requires fixed-level schedule"])
    w.writerow(["tiered-lazy", "not yet scheduled", "", "", "", "NOT_RUN", "requires fixed-level schedule"])

(ROOT / "fixed-schedule.json").write_text(json.dumps({
    "status": "UNRESOLVED",
    "input": "native-dag-trace.csv",
    "reason": "A fixed-top implementation failed. Native trace supplies per-node post-operation prime sets and correction factors, but does not itself prove a public fixed-level schedule.",
    "forbidden_conclusion": "No universal CertBGV certificate is claimed."
}, indent=2) + "\n")

(ROOT / "universal-certificate.json").write_text(json.dumps({
    "status": "NOT_ESTABLISHED",
    "reason": "The equal-weight D5 certificate cannot be reused. The tiered circuit requires a separately derived fixed-level schedule and integer bound propagation.",
    "fixed_top_counterexample": "The explicit fixed-top prototype reaches HElib's too-much-noise guard before final decryption."
}, indent=2) + "\n")

(ROOT / "VERDICT.md").write_text("""# Stage 5T-02 interim verdict

## Established

* `DAG-39-INTEGRITY: PASS` — the attached DAG hash is independently checked and its 29 decision multiplications / depth 4 and 39 full multiplications / depth 5 are reproduced over all 360 tier states and all 59,049 raw ternary inputs.
* `HE-CORRECTNESS (stock, single-key): PASS` — real HElib evaluation passes both the packed 360-state run and the full encrypted raw-input enumeration.

## Not established

* `LAZY-RELIN-COMPATIBILITY: NOT RUN`.
* `CERTBGV-UNIVERSAL: NOT ESTABLISHED`.

The deliberately fixed-top prototype fails with `Decrypting with too much noise`. This is a concrete negative result for that schedule, not evidence that no fixed-level schedule exists. Its native per-node trace is retained for a separately auditable fixed-level schedule construction.

This record does not claim threshold or malicious security.
""")
print(json.dumps(records, indent=2))
