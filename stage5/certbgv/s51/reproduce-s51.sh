#!/usr/bin/env bash
set -euo pipefail
python3 /home/liguiping/iwmc-stage5-s51/s51_audit.py
exit 1 # fail closed: essential proof obligations remain unverified
