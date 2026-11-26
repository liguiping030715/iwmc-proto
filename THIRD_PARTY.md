# Third-Party Provenance

This file records the exact third-party state used by the IWMC snapshot. The
top-level repository pins upstream commits as submodules and keeps IWMC's local
LaZer delta as an auditable patch plus two overlay files.

## HElib

| Field | Value |
|---|---|
| Upstream | https://github.com/homenc/HElib |
| Commit | `3e337a66a91a92d49de6a9505340826b0eb71081` |
| Tag | `v2.3.0` |
| Submodule path | `third_party/HElib` |
| License | Apache-2.0 (`LICENSE.md` upstream) |
| Working-tree delta | none tracked; only an untracked local `install/` build prefix existed |

## LaZer

| Field | Value |
|---|---|
| Upstream | https://github.com/lazer-crypto/lazer |
| Commit | `10eafeca4cd53ff4fc54193dce904dbd0026fefd` |
| Submodule path | `third_party/lazer` |
| License | MIT (`LICENSE` upstream) |
| Nested `src/labrador` pin | `8b6626b26afd4c0162ddd089759d21d3d51bfbdf` |
| Working-tree delta | 6 tracked files modified, 2 IWMC-only `.inc` files added |

The LaZer commit is reachable upstream but is not the current tip of `main`; the
submodule therefore pins the exact historical commit rather than a moving branch.
LaZer records its nested `src/labrador` submodule with an SSH URL; the bootstrap
script rewrites that URL to HTTPS in the local clone so no GitHub SSH key is
required.

### LaZer local delta

Tracked modifications captured by `third_party/patches/lazer-iwmc.patch`:

| File | Change |
|---|---|
| `scripts/lnp-tbox-codegen.sage` | codegen adjustment |
| `src/lazer-in2.h` | declares `lnp_tbox_statement_hash` |
| `src/lin-proofs.c` | fixes `z3_`/`z4_` initialization and `beta` offset; `loff3` loop bound |
| `src/lnp-quad.c` | IWMC trace messages |
| `src/lnp-tbox.c` | IWMC statement binding and proof I/O integration |
| `src/lnp.c` | includes `iwmc-proofio.inc` |

Diff stat: **6 files changed, 301 insertions(+), 53 deletions(-)**.

Two files are untracked upstream and therefore supplied as an overlay:

| Overlay file | Lines | SHA-256 |
|---|---:|---|
| `third_party/lazer-overlay/src/iwmc-proofio.inc` | 18 | `f199b7f6e481c3aafa0ddb570c0d8d203abc1147267127a159040a1e127183aa` |
| `third_party/lazer-overlay/src/iwmc-selector.inc` | 177 | `197a9fb2bba79d9406bd617b357505e2e81b7428424a1b7317465cda2b579361` |

Patch checksum:

```text
ac030e361fb9865c24d0ac10a78d0f1e2c6d7a79a26074d023a892de40f9ba5c  third_party/patches/lazer-iwmc.patch
```

The patch was verified in both directions:

- `git apply --check --reverse` on the original dirty LaZer worktree: **OK**
- `git apply --check` on a clean worktree at `10eafeca...`: **OK**

`src/iwmc-selector.inc.bak` existed only as an editor backup and is intentionally
excluded.

## Reproduction

```bash
./scripts/bootstrap_deps.sh
```

The script initializes the submodules, applies the patch, copies the overlay, and
verifies the pinned commits. It does not download or commit binary build products.
