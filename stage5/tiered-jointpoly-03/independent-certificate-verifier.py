#!/usr/bin/env python3
"""Fail-closed exact-integer checker for the Tiered-D5 certificate carriers.

The current propagation is deliberately conservative and vacuous. This
checker verifies every emitted integer inequality independently of floating
point noise metadata and rejects any attempt to promote a vacuous carrier.
"""
import json
from pathlib import Path

root = Path(__file__).resolve().parent
for route in ("eager", "lazy"):
    cert = json.loads((root / f"{route}-universal-certificate.json").read_text())
    nodes = cert.get("nodes", [])
    if not nodes:
        raise SystemExit(f"{route}: empty certificate")
    actual = all(int(n["Q"]) > 6 * int(n["A"]) for n in nodes)
    expected = "PROVED-CONDITIONAL" if actual else "VACUOUS"
    if cert.get("status") != expected:
        raise SystemExit(f"{route}: status does not match exact inequalities")
    for n in nodes:
        if int(n["Q_minus_6A"]) != int(n["Q"]) - 6 * int(n["A"]):
            raise SystemExit(f"{route}: margin mismatch at {n['name']}")
    print(f"PASS: {route} exact carrier is {expected}")
