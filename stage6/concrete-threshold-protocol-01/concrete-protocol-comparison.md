# Concrete protocol comparison

Selected primary route: Brakerski, Friedman, Marmor, Mutzari, Spiizer, Trieu,
Threshold FHE with Efficient Asynchronous Decryption, ePrint 2025/712.
It explicitly describes a BGV instantiation, Shamir sharing, distributed
public/relinearization material, preprocessing, share correctness mechanisms,
and a malicious model. We use its synchronous static-corruption restriction
for a first implementation target.

Mouchet et al. PoPETs 2021 is passive RLWE-MHE; Mouchet et al. J Cryptology
2023 adds threshold access structure but documents repeated-decryption leakage
without re-randomization. PELTA is a malicious-MFHE proof-system candidate,
not a replacement threshold-decryption construction. Ajax USENIX 2026 avoids
noise flooding through mask-then-open but is FHEW-like; its claimed possible
extension to BGV is not an HElib-BGV adaptation proof. ePrint 2025/699 gives
malicious threshold-FHE mechanisms but requires stronger threshold/MPC
conditions. Thus none can be grafted unchanged onto the frozen single-key
HElib artifacts.

Sources: https://eprint.iacr.org/2025/712 ,
https://petsymposium.org/popets/2021/popets-2021-0071.pdf ,
https://doi.org/10.1007/s00145-023-09452-8 ,
https://s-chtl.github.io/publication/pelta/ ,
https://www.usenix.org/conference/usenixsecurity26/presentation/hu-zhenkai ,
https://eprint.iacr.org/2025/699 .
