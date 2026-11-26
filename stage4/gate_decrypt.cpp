// gate_decrypt.cpp -- Stage 4 / Gate DECRYPT
//
// Question: can a hand-rolled threshold fusion (sum of partial-decryption
// phases, then extract the final bit) reproduce HElib's SecKey::Decrypt
// semantics exactly?
//
// The answer depends on ONE detail, and it is not the one people usually
// guess.  HElib's Decrypt does:
//
//     ptxt.toPoly(plaintxt);                  // centred representative
//     PolyRed(plaintxt, p, /*abs=*/true);     // c %= p, then if (c<0) c += p
//
// PolyRed reduces MOD p FIRST and only then normalises the sign.  A naive
// fusion instead normalises modulo Q first ("make the phase non-negative")
// and reduces mod p afterwards.  For odd Q those two orders disagree exactly
// when the centred phase coefficient is negative and odd:
//
//     c = -1 :  PolyRed -> (-1 % 2) + 2 = 1        (correct)
//     c = -1 :  naive   -> (-1 + Q) % 2 = 0        (wrong, Q is odd)
//
// This gate measures how often that happens on real BGV ciphertexts, at every
// stage of the IWMC circuit, across several RNS levels.
//
// Modes:
//   --toy            integer-only witness for q=17, phase=-1 (no HElib)
//   --real           full IWMC circuit on profile B, all stages
//   --stress N       N random legal ciphertexts through the same circuit
//
// Output: one JSON object per line on stdout, human notes on stderr.

#include "iwmc_he_core.hpp"

#include <NTL/BasicThreadPool.h>
#include <helib/norms.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace iwmc;

namespace {

// ---------------------------------------------------------------- toy model

// A "phase" is an integer in Z; the plaintext modulus is p; the ciphertext
// modulus is q.  We model the two extraction orders directly.
long residue_p(long v, long p)
{
  const long r = v % p;
  return r < 0 ? r + p : r;
}

struct ToyCase
{
  const char* name;
  long phase;   // centred phase representative
  long p;
  long q;
  long expected; // true plaintext bit
};

int run_toy()
{
  // q = 17 is odd, exactly like every HElib BGV ciphertext modulus.
  // phase = -1 encodes the plaintext 1, because -1 = 1 - 2*1.
  const std::vector<ToyCase> cases = {
      {"q17_phase_m1", -1, 2, 17, 1},
      {"q17_phase_p1", 1, 2, 17, 1},
      {"q17_phase_0", 0, 2, 17, 0},
      {"q17_phase_m3", -3, 2, 17, 1},
      {"q17_phase_m2", -2, 2, 17, 0},
      {"q17_phase_16", 16, 2, 17, 0}, // the non-negative image of -1
  };

  std::printf("{\"gate\":\"DECRYPT\",\"mode\":\"toy\",\"q\":17,\"p\":2,"
              "\"note\":\"integer witness only; not an HElib parameter\"}\n");
  long mismatches_nn = 0, mismatches_cen = 0;
  for (const auto& c : cases) {
    // (a) naive fusion: make the phase non-negative mod q, then reduce mod p
    long v = c.phase % c.q;
    if (v < 0)
      v += c.q;
    const long naive = v % c.p;

    // (b) centred fusion: reduce mod p directly from the centred value
    const long centred = residue_p(c.phase, c.p);

    // (c) HElib's own order, reproduced: (c % p) then if (c<0) c += p
    long helib = c.phase % c.p;
    if (helib < 0)
      helib += c.p;

    const bool ok_nn = naive == c.expected;
    const bool ok_cen = centred == c.expected;
    const bool ok_helib = helib == c.expected;
    if (!ok_nn)
      ++mismatches_nn;
    if (!ok_cen)
      ++mismatches_cen;
    std::printf("{\"case\":\"%s\",\"phase\":%ld,\"expected\":%ld,"
                "\"naive_nonneg\":%ld,\"centred\":%ld,\"helib_order\":%ld,"
                "\"naive_ok\":%s,\"centred_ok\":%s,\"helib_ok\":%s}\n",
                c.name, c.phase, c.expected, naive, centred, helib,
                ok_nn ? "true" : "false", ok_cen ? "true" : "false",
                ok_helib ? "true" : "false");
  }
  std::printf("{\"gate\":\"DECRYPT\",\"mode\":\"toy_summary\","
              "\"cases\":%zu,\"naive_mismatches\":%ld,\"centred_mismatches\":%ld,"
              "\"verdict\":\"%s\"}\n",
              cases.size(), mismatches_nn, mismatches_cen,
              (mismatches_nn > 0 && mismatches_cen == 0) ? "NAIVE_FUSION_BROKEN" : "CHECK");
  return (mismatches_nn > 0 && mismatches_cen == 0) ? 0 : 2;
}

// --------------------------------------------------------------- real HElib

struct StageStats
{
  std::string stage;
  long width = 0;
  long levels = 0;      // number of active RNS primes
  long slots = 0;
  long negative_coeffs = 0;    // centred phase coefficients that are negative
  long negative_odd = 0;       // negative AND odd -> naive fusion flips the bit
  long slots_flipped = 0;      // decoded slots where naive != native
  long slots_checked = 0;
  long centred_mismatch = 0;   // should always be zero
  long max_abs_phase = 0;
  bool native_ok = true;
};

// Decode a ZZX whose coefficients are already reduced into [0, p) using the
// EncryptedArray appropriate for this ciphertext width.
class WideDecoder
{
  const helib::Context& context_;
  std::map<long, std::unique_ptr<helib::Context>> extra_;

public:
  explicit WideDecoder(const helib::Context& context) : context_(context) {}

  const helib::EncryptedArray& ea_for(long width)
  {
    if (width == context_.getR())
      return context_.getEA();
    auto& slot = extra_[width];
    if (!slot) {
      slot.reset(helib::ContextBuilder<helib::BGV>()
                     .m(context_.getM())
                     .p(2)
                     .r(width)
                     .buildModChain(false)
                     .buildPtr());
    }
    return slot->getEA();
  }
};

std::vector<long> decode_reduced(WideDecoder& dec, const NTL::ZZX& poly, long width, long p,
                                 const char* where)
{
  const auto& ea = dec.ea_for(width);
  std::vector<NTL::ZZX> slots;
  ea.decode(slots, poly);
  std::vector<long> out;
  out.reserve(slots.size());
  for (std::size_t i = 0; i < slots.size(); ++i) {
    const auto& s = slots[i];
    long v = 0;
    if (NTL::deg(s) > 0) {
      std::fprintf(stderr,
                   "DIAG nonconstant where=%s slot=%zu deg=%ld p=%ld width=%ld\n",
                   where, i, NTL::deg(s), p, width);
      throw std::runtime_error("nonconstant plaintext in a slot");
    }
    if (!NTL::IsZero(s))
      v = residue(NTL::conv<long>(NTL::ConstTerm(s)), p);
    out.push_back(v);
  }
  return out;
}

void analyse_stage(const std::string& name, const helib::Ctxt& ct,
                   const helib::SecKey& key, WideDecoder& dec, StageStats& stats)
{
  const auto& context = key.getContext();
  const long ptxt_space = ct.getPtxtSpace();   // p^r, the real plaintext modulus
  const long p = context.getP();               // the base prime, 2 here
  const double Q_bits = context.logOfProduct(ct.getPrimeSet()) / std::log(2.0);

  // 1. the library's own answer
  NTL::ZZX native_plain;
  key.Decrypt(native_plain, ct);

  // 2. the unreduced phase: exactly the ZZX HElib is about to run PolyRed on
  NTL::ZZX phase;
  key.Decrypt(native_plain, ct, phase);

  const NTL::ZZ Q = context.productOfPrimes(ct.getPrimeSet());
  const long width = ct.effectiveR();
  const long levels = ct.getPrimeSet().card();

  const auto native_slots = decode_reduced(dec, native_plain, width, ptxt_space, "native");

  // Reproduce HElib's PolyRed(plaintxt, ptxt_space, /*abs=*/true) exactly:
  //   c %= ptxt_space;  if (c < 0) c += ptxt_space;
  // HElib then multiplies by (Q * intFactor)^{-1} mod ptxt_space, so the
  // reduced phase equals the plaintext only up to ONE global constant.
  // Verifying that relation is enough to show the centred order is right,
  // and it avoids feeding a possibly-invalid polynomial to EncryptedArray.
  NTL::ZZX centred_zzx;
  NTL::ZZX naive_zzx;
  long negative = 0, negative_odd = 0, max_bits = 0, coeff_disagreements = 0;
  const long deg = NTL::deg(phase);
  for (long j = 0; j <= deg; ++j) {
    const NTL::ZZ c = NTL::coeff(phase, j);
    const NTL::ZZ ac = NTL::abs(c);
    if (NTL::NumBits(ac) > max_bits)
      max_bits = NTL::NumBits(ac);
    if (NTL::sign(c) < 0) {
      ++negative;
      if (NTL::IsOdd(c))
        ++negative_odd;
    }

    NTL::ZZ w = c % NTL::ZZ(ptxt_space);
    if (NTL::sign(w) < 0)
      w += NTL::ZZ(ptxt_space);
    NTL::SetCoeff(centred_zzx, j, w);

    NTL::ZZ v = c % Q;
    if (NTL::sign(v) < 0)
      v += Q;
    v %= NTL::ZZ(ptxt_space);
    NTL::SetCoeff(naive_zzx, j, v);

    if (v != w)
      ++coeff_disagreements;
  }

  // Verify that native_plain and centred_zzx differ by ONE global factor:
  //   native[j] * centred[j0] == native[j0] * centred[j]   (mod ptxt_space)
  // This needs no modular inverse, so it also works when every centred
  // coefficient is even (which happens for p^r = 256 on some stages).
  long factor = -1;
  long factor_violations = 0;
  long j0 = -1;
  for (long j = 0; j <= deg && j0 < 0; ++j)
    if (NTL::conv<long>(NTL::coeff(centred_zzx, j)) != 0)
      j0 = j;
  if (j0 >= 0) {
    const long c0 = NTL::conv<long>(NTL::coeff(centred_zzx, j0));
    const long n0 = NTL::conv<long>(NTL::coeff(native_plain, j0));
    for (long j = 0; j <= deg; ++j) {
      const long cj = NTL::conv<long>(NTL::coeff(centred_zzx, j));
      const long nj = NTL::conv<long>(NTL::coeff(native_plain, j));
      if (NTL::MulMod(nj, c0, ptxt_space) != NTL::MulMod(n0, cj, ptxt_space))
        ++factor_violations;
    }
    // report the factor when it is uniquely determined
    if (std::gcd(c0, ptxt_space) == 1)
      factor = NTL::MulMod(n0, NTL::InvMod(c0, ptxt_space), ptxt_space);
  }

  long cen_bad = 0;
  const long n = native_slots.size();
  // Only an actual violation means the centred order is wrong; an unknown
  // factor merely means no coefficient was invertible (all even), which the
  // ratio test already ruled out.
  if (factor_violations != 0)
    cen_bad = 1;

  // EncryptedArray::decode only accepts vectors in the image of encode(); an
  // arbitrary {0,1} coefficient vector is NOT such an image, and decoding it
  // yields non-constant slots (or worse).  So the naive polynomial cannot be
  // decoded at all -- which is a stronger failure than a flipped bit.  The
  // coefficient-level count is therefore the honest metric: when
  // ptxt_space == p those coefficients ARE the bits.
  const long flipped = (ptxt_space == p) ? coeff_disagreements : -1;

  stats.stage = name;
  stats.width = width;
  stats.levels = levels;
  stats.slots = n;
  stats.negative_coeffs = negative;
  stats.negative_odd = negative_odd;
  stats.slots_flipped = flipped;
  stats.slots_checked = n;
  stats.centred_mismatch = cen_bad;
  stats.max_abs_phase = max_bits;
  stats.native_ok = cen_bad == 0;

  std::printf("{\"gate\":\"DECRYPT\",\"mode\":\"real\",\"stage\":\"%s\","
              "\"p\":%ld,\"ptxt_space\":%ld,\"width\":%ld,\"rns_levels\":%ld,"
              "\"log2Q\":%.1f,\"slots\":%ld,\"negative_coeffs\":%ld,"
              "\"negative_odd\":%ld,\"coeff_disagreements\":%ld,"
              "\"global_factor\":%ld,\"factor_violations\":%ld,"
              "\"coeffs_flipped_by_naive\":%ld,\"centred_mismatch\":%ld,"
              "\"max_phase_bits\":%ld,\"phase_deg\":%ld,\"Q_bits_int\":%ld}\n",
              name.c_str(), p, ptxt_space, width, levels, Q_bits, n, negative,
              negative_odd, coeff_disagreements, factor, factor_violations,
              flipped, cen_bad, max_bits, deg, NTL::NumBits(Q));
}

// Run one full IWMC case and analyse every intermediate stage.
void run_case(const std::string& tag, const TaskConfig& task, const Labels& labels,
              long m, long bits, long columns)
{
  auto context = build_context(m, task.r0, bits, columns);
  const auto& ea = context.getEA();
  helib::SecKey key(context);
  key.GenSecKey(0, 2);
  helib::PubKey pub(key);
  WideDecoder dec(context);

  std::printf("{\"gate\":\"DECRYPT\",\"mode\":\"context\",\"case\":\"%s\","
              "\"m\":%ld,\"slots\":%ld,\"p\":%ld,\"r0\":%ld,\"log2Q\":%.1f,"
              "\"security\":%.1f}\n",
              tag.c_str(), m, ea.size(), 2L, task.r0,
              context.logOfProduct(context.getCtxtPrimes()) / std::log(2.0),
              context.securityLevel());

  std::vector<helib::Ctxt> encrypted;
  encrypted.reserve(task.K);
  for (const auto& row : labels) {
    helib::Ctxt ct(pub);
    ea.encrypt(ct, pub, encode_labels(row, modulus(task.r0)));
    encrypted.push_back(std::move(ct));
  }

  auto observe = [](std::string_view, const helib::Ctxt&) {};
  std::vector<StageStats> stats;

  // stage: inputs
  {
    StageStats s;
    analyse_stage("input", encrypted.front(), key, dec, s);
    stats.push_back(s);
  }

  auto totals = weighted_totals(task, encrypted, observe, true);
  {
    StageStats s;
    analyse_stage("V_after_relin", totals.V, key, dec, s);
    stats.push_back(s);
  }
  {
    StageStats s;
    analyse_stage("L", totals.L, key, dec, s);
    stats.push_back(s);
  }

  auto score = proportional_numerator(task, totals);
  {
    StageStats s;
    analyse_stage("S_numerator", score, key, dec, s);
    stats.push_back(s);
  }

  finish_proportion(task, score);
  {
    StageStats s;
    analyse_stage("S", score, key, dec, s);
    stats.push_back(s);
  }

  align_thresholds(task, score, totals.V);
  {
    StageStats s;
    analyse_stage("S_aligned", score, key, dec, s);
    stats.push_back(s);
  }
  {
    StageStats s;
    analyse_stage("V_aligned", totals.V, key, dec, s);
    stats.push_back(s);
  }

  auto ratio = extract_msb(score, task.r, true);
  {
    StageStats s;
    analyse_stage("I_S", ratio, key, dec, s);
    stats.push_back(s);
  }

  auto coverage = extract_msb(totals.V, task.r_V, true);
  {
    StageStats s;
    analyse_stage("I_V", coverage, key, dec, s);
    stats.push_back(s);
  }

  auto output = bit_and(std::move(ratio), coverage);
  {
    StageStats s;
    analyse_stage("output", output, key, dec, s);
    stats.push_back(s);
  }

  // oracle agreement: the library path must match the integer oracle
  const auto expected = eval_plaintext(task, labels, ea.size());
  long oracle_bad = 0;
  NTL::ZZX native_plain;
  key.Decrypt(native_plain, output);
  const auto native_slots = decode_reduced(dec, native_plain, output.effectiveR(), 2, "oracle");
  for (long i = 0; i < std::min<long>(native_slots.size(), (long) expected.size()); ++i)
    if (native_slots[i] != expected[i].I)
      ++oracle_bad;

  long total_flipped = 0, total_cen_bad = 0, total_slots = 0, bit_stages = 0;
  for (const auto& s : stats) {
    if (s.slots_flipped >= 0) {
      total_flipped += s.slots_flipped;
      ++bit_stages;
    }
    total_cen_bad += s.centred_mismatch;
    total_slots += s.slots_checked;
  }

  std::printf("{\"gate\":\"DECRYPT\",\"mode\":\"case_summary\",\"case\":\"%s\","
              "\"stages\":%zu,\"bit_stages\":%ld,\"slots_checked\":%ld,"
              "\"coeffs_flipped_by_naive\":%ld,\"centred_mismatch\":%ld,"
              "\"oracle_mismatch\":%ld,\"native_matches_oracle\":%s}\n",
              tag.c_str(), stats.size(), bit_stages, total_slots, total_flipped,
              total_cen_bad, oracle_bad, oracle_bad == 0 ? "true" : "false");
}

} // namespace

int main(int argc, char** argv)
{
  std::string mode = argc > 1 ? argv[1] : "--toy";
  try {
    NTL::SetNumThreads(1);
    if (mode == "--toy")
      return run_toy();

    if (mode == "--real") {
      // Profile B, the live-proof configuration: K=10, W=40, V_min=20, rho=3/4.
      const std::vector<long> weights(10, 4);
      const TaskConfig task(14, 73, 3, 4, 20, weights);
      auto labels = random_labels(task, 1024, 20261123);
      run_case("B_d14_M73", task, labels, 21845, 300, 6);
      return 0;
    }

    if (mode == "--stress") {
      const long n = argc > 2 ? std::atol(argv[2]) : 8;
      const std::vector<long> weights(10, 4);
      const TaskConfig task(14, 73, 3, 4, 20, weights);
      for (long r = 0; r < n; ++r) {
        auto labels = random_labels(task, 1024, 20261123 + 7919 * r);
        run_case("B_stress_r" + std::to_string(r), task, labels, 21845, 300, 6);
      }
      return 0;
    }

    std::fprintf(stderr, "usage: %s --toy | --real | --stress N\n", argv[0]);
    return 2;
  } catch (const std::exception& e) {
    std::fprintf(stderr, "ERROR %s\n", e.what());
    return 1;
  }
}
