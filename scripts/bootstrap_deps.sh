#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HELIB="$ROOT/third_party/HElib"
LAZER="$ROOT/third_party/lazer"
PATCH="$ROOT/third_party/patches/lazer-iwmc.patch"
OVERLAY="$ROOT/third_party/lazer-overlay/src"

echo "[1/4] initializing submodules"
git -C "$ROOT" submodule update --init third_party/HElib third_party/lazer
# Upstream LaZer records labrador as an SSH URL; use HTTPS so clones work without
# a GitHub SSH key. This changes only the local clone's submodule config.
git -C "$LAZER" config submodule.src/labrador.url https://github.com/lattice-dogs/labrador.git
git -C "$LAZER" submodule update --init --recursive

echo "[2/4] verifying pinned commits"
HELIB_HEAD="$(git -C "$HELIB" rev-parse HEAD)"
LAZER_HEAD="$(git -C "$LAZER" rev-parse HEAD)"
test "$HELIB_HEAD" = "3e337a66a91a92d49de6a9505340826b0eb71081" || {
  echo "HElib commit mismatch: $HELIB_HEAD" >&2
  exit 1
}
test "$LAZER_HEAD" = "10eafeca4cd53ff4fc54193dce904dbd0026fefd" || {
  echo "LaZer commit mismatch: $LAZER_HEAD" >&2
  exit 1
}
echo "HElib=$HELIB_HEAD"
echo "LaZer=$LAZER_HEAD"

echo "[3/4] applying IWMC LaZer delta"
if git -C "$LAZER" apply --check "$PATCH"; then
  git -C "$LAZER" apply "$PATCH"
  echo "patch applied"
elif git -C "$LAZER" apply --check --reverse "$PATCH"; then
  echo "patch already applied"
else
  echo "LaZer patch does not apply cleanly; inspect third_party/lazer" >&2
  exit 1
fi

install -m 0644 "$OVERLAY/iwmc-proofio.inc" "$LAZER/src/iwmc-proofio.inc"
install -m 0644 "$OVERLAY/iwmc-selector.inc" "$LAZER/src/iwmc-selector.inc"
echo "overlay files installed"

echo "[4/4] dependency state"
git -C "$LAZER" status --short | sed -n '1,12p'
echo
echo "Dependencies are materialized. CMake currently expects:"
echo "  \$HOME/iwmc-helib-v2.3.0  -> $HELIB"
echo "  \$HOME/iwmc-lazer         -> $LAZER"
echo "If those paths do not exist, create symlinks or adjust CMakeLists.txt."
