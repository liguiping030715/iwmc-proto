# IWMC Proto

IWMC is a research prototype for encrypted institution-level weighted aggregation,
threshold evaluation, projection/witness bridges, and Stage 4 audit gates built on
HElib's BGV implementation.

This repository is a source snapshot, not a production system and not a security
proof. The code is intended for reproducible research and audit work.

## Repository layout

| Path | Purpose |
|---|---|
| `main_bench.cpp` | Main benchmark / Stage 3 path (1024-slot B-group circuit) |
| `cross_bench.cpp` | Large-weight cross benchmark (`bW=10000`, `M=1`) |
| `iwmc_he_core.hpp` | BGV context construction and homomorphic circuit primitives |
| `iwmc_oracle.hpp` | Plaintext task model and oracle semantics |
| `bridge_projection.cpp` | Projection export / matrix / sample / benchmark modes |
| `bridge_witness.cpp` | Witness generation and JSON-backed ciphertext handling |
| `bridge_project.cpp` | A/B, single/dual bridge projection driver |
| `stage4/gate_decrypt.cpp` | Gate DECRYPT: threshold-fusion vs `SecKey::Decrypt` semantics |
| `stage4/gate_auth.cpp` | Gate AUTH: what a ciphertext hash can and cannot authenticate |
| `reduction_audit.cpp` | Reduction-order audit |
| `sampler_compare.cpp` | Sampler comparison utility |
| `server_pair.cpp` | Two-server evaluation path |
| `probe.cpp`, `bridge_abi_probe.c`, `bridge_xof.c` | ABI / XOF probes |
| `third_party/patches/lazer-iwmc.patch` | IWMC local delta against pinned LaZer |
| `third_party/lazer-overlay/src/` | Two IWMC-only LaZer include files |

## Dependencies

Dependencies are pinned as Git submodules; IWMC's local LaZer changes are kept as
a patch plus a small overlay rather than silently vendoring a modified third-party
tree.

| Dependency | Pin | License |
|---|---|---|
| [HElib](https://github.com/homenc/HElib) | `3e337a66a91a92d49de6a9505340826b0eb71081` (`v2.3.0`) | Apache-2.0 |
| [LaZer](https://github.com/lazer-crypto/lazer) | `10eafeca4cd53ff4fc54193dce904dbd0026fefd` | MIT |
| LaZer nested `src/labrador` | `8b6626b26afd4c0162ddd089759d21d3d51bfbdf` | see upstream |

See [`THIRD_PARTY.md`](THIRD_PARTY.md) for the exact local delta and checksums.

## Clone and materialize dependencies

```bash
git clone --recursive https://github.com/liguiping030715/iwmc-proto.git
cd iwmc-proto
./scripts/bootstrap_deps.sh
```

`bootstrap_deps.sh` initializes both submodules, recursively initializes LaZer's
nested `labrador` (overriding its upstream SSH URL with HTTPS), applies
`third_party/patches/lazer-iwmc.patch`, and copies the two IWMC-only `.inc` files
into `third_party/lazer/src/`.

## Build

The original CMake file expects the dependencies at the historical paths
`$HOME/iwmc-helib-v2.3.0` and `$HOME/iwmc-lazer`. On a fresh clone, either create
those symlinks or adjust the CMake paths:

```bash
# Only if these paths do not already exist:
ln -s "$PWD/third_party/HElib" "$HOME/iwmc-helib-v2.3.0"
ln -s "$PWD/third_party/lazer" "$HOME/iwmc-lazer"
```

Build HElib and install it where CMake can find `helibConfig.cmake`, then build
IWMC:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="$HOME/.local/iwmc-helib-2.3"
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The `iwmc_project` target additionally needs LaZer's `liblazer.a` and HEXL's
static library under the paths referenced in `CMakeLists.txt`. Those binary
artifacts are intentionally not committed.

## What is intentionally not in the repository

- `build/` outputs, object files, static/shared libraries, and logs
- Generated test data and benchmark result dumps
- Third-party build trees and installed prefixes
- Any credential or machine-specific key material

## Scope and limitations

- This is research code; it has not received a production security review.
- `stage4/gate_decrypt.cpp` demonstrates a semantic pitfall in hand-rolled
  threshold fusion; it is not a replacement for HElib decryption.
- `stage4/gate_auth.cpp` demonstrates why a ciphertext hash alone does not
  authenticate that a sanctioned circuit was evaluated.
- Benchmark numbers depend on machine, HElib build flags, and thread settings;
  they are not part of this source snapshot.

## License

No license has been declared for the first-party IWMC source in this repository.
Third-party components remain under their upstream licenses; see
[`THIRD_PARTY.md`](THIRD_PARTY.md). Contact the repository owner before reuse.
