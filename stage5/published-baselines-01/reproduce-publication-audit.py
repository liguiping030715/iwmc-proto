#!/usr/bin/env python3
"""Offline structural validation; no third-party code is fetched or timed."""
import json
from pathlib import Path
root = Path(__file__).resolve().parent
manifest = json.loads((root / "publication-manifest.json").read_text())
required = {"IZ21", "MMN23", "MMN22", "MMNFN24", "JOINTPOLY_D5", "MPSPDZ"}
items = {x["id"]: x for x in manifest["candidates"]}
assert set(items) == required
for ident, item in items.items():
    assert item["source_verified"] and item["fairness_conditions"], ident
    if ident not in {"JOINTPOLY_D5", "MPSPDZ"}: assert item["publication_url"], ident
    if item["adaptation_status"] != "N/A": assert item["adaptation_status"] in {"NOT_IMPLEMENTED", "PLANNED_ONLY"}, ident
print("PASS: six candidates labelled; no false third-party reproduction claim")
