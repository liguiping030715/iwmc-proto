#!/usr/bin/env bash
# Verify the IWMC v0.1.0 freeze record against this checkout.
# Usage: bash freeze/verify_freeze.sh
# Requires: git, sha256sum, python3. No network access.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 2
ROOT=$(pwd)
FAIL=0
ok()  { printf 'OK   %s\n' "$*"; }
bad() { printf 'FAIL %s\n' "$*"; FAIL=1; }

echo "== IWMC freeze verification"
echo "   root: $ROOT"

# --- 1. freeze documents
if [ -f freeze/FREEZE.sha256 ]; then
  if sha256sum -c --quiet freeze/FREEZE.sha256; then
    ok "FREEZE.md and freeze-manifest.json hashes"
  else
    bad "FREEZE.md or freeze-manifest.json hash mismatch"
  fi
else
  bad "freeze/FREEZE.sha256 missing"
fi

# --- 2. annotated tags
for t in v0.1.0 research-jointpoly-d5-v0.1.0 research-certbgv-v0.1.0 research-certbgv-kernel-v0.1.0; do
  if git rev-parse -q --verify "refs/tags/$t" >/dev/null 2>&1; then
    if [ "$(git cat-file -t "refs/tags/$t" 2>/dev/null)" = "tag" ]; then
      ok "tag $t is annotated"
    else
      bad "tag $t exists but is not annotated"
    fi
  else
    bad "tag $t missing"
  fi
done

# --- 3. per-ref content
REFS_TSV=$(mktemp)
python3 - "$REFS_TSV" <<'PY'
import json, sys
m = json.load(open('freeze/freeze-manifest.json'))
with open(sys.argv[1], 'w') as out:
    for r in m['refs']:
        out.write('\t'.join([r['branch'], r['content_commit'], r['tag'],
                             r['sums_file'], str(r['file_count'])]) + '\n')
PY
if [ ! -s "$REFS_TSV" ]; then
  bad "cannot read freeze/freeze-manifest.json"
fi

while IFS=$'\t' read -r br commit tag sums count; do
  [ -z "${br:-}" ] && continue
  target=$(git rev-parse -q --verify "refs/tags/$tag^{commit}" 2>/dev/null || true)
  if [ -z "$target" ]; then
    bad "$br: tag $tag does not resolve"
    continue
  fi
  if [ "$br" = "main" ]; then
    drift=$(git diff --name-only "$commit" "$target" -- . ':(exclude)freeze' | wc -l | tr -d ' ')
    if [ "$drift" = "0" ]; then
      ok "$br: $tag differs from $commit only under freeze/"
    else
      bad "$br: $tag changes $drift file(s) outside freeze/"
    fi
  else
    if [ "$target" = "$commit" ]; then
      ok "$br: $tag -> $commit"
    else
      bad "$br: $tag -> $target but manifest records $commit"
    fi
  fi

  tmp=$(mktemp -d)
  if git archive --format=tar "$tag" 2>/dev/null | tar -x -C "$tmp" 2>/dev/null; then
    n=$(wc -l < "$sums" | tr -d ' ')
    if [ "$n" != "$count" ]; then
      bad "$br: $sums has $n entries, manifest records $count"
    fi
    if ( cd "$tmp" && sha256sum -c --quiet "$ROOT/$sums" ); then
      ok "$br: $n file hashes match $sums"
    else
      bad "$br: file hash mismatch in $sums"
    fi
  else
    bad "$br: cannot extract tree of $tag"
  fi
  rm -rf "$tmp"
done < "$REFS_TSV"
rm -f "$REFS_TSV"

echo "== result: $([ "$FAIL" -eq 0 ] && echo PASS || echo FAIL)"
exit "$FAIL"
