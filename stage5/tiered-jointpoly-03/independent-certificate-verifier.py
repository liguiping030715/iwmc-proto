#!/usr/bin/env python3
"""Fail-closed verifier for the Tiered-D5 certificate carrier.

It deliberately refuses a `PROVED-CONDITIONAL` status until every node has
independently reproducible exact integer Q and A values.  This prevents a
successful finite HE test from becoming a universal-bound claim.
"""
import json
from pathlib import Path

root = Path(__file__).resolve().parent
cert = json.loads((root / "universal-certificate.json").read_text())
required = {"status", "reason", "missing_prerequisites"}
if not required <= cert.keys():
    raise SystemExit("malformed certificate carrier")
if cert["status"] == "PROVED-CONDITIONAL":
    nodes = cert.get("nodes", [])
    if not nodes or any(int(n["Q"]) <= 6 * int(n["A"]) for n in nodes):
        raise SystemExit("invalid claimed universal certificate")
    print("PASS: exact node certificate")
elif cert["status"] == "UNVERIFIED":
    print("PASS: fail-closed UNVERIFIED carrier")
else:
    raise SystemExit("unknown certificate status")
