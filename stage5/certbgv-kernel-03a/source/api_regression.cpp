#include <helib/helib.h>

#include <fstream>
#include <iostream>
#include <random>
#include <vector>

using namespace helib;

namespace {
constexpr long p = 193;
constexpr long K = 10;

long modp(long x)
{
  x %= p;
  return x < 0 ? x + p : x;
}

std::vector<long> decryptSlots(const Context& context,
                               const SecKey& secretKey,
                               const Ctxt& ciphertext)
{
  NTL::ZZX polynomial;
  secretKey.Decrypt(polynomial, ciphertext);
  std::vector<long> slots;
  context.getEA().decode(slots, polynomial);
  return slots;
}

bool equals(const std::vector<long>& left, const std::vector<long>& right)
{
  if (left.size() != right.size())
    return false;
  for (std::size_t i = 0; i < left.size(); ++i)
    if (modp(left[i]) != modp(right[i]))
      return false;
  return true;
}

bool runX4(const Context& context,
           const SecKey& secretKey,
           const PubKey& publicKey,
           const std::vector<std::vector<long>>& inputs)
{
  const IndexSet top = context.getCtxtPrimes();
  IndexSet q10(top); q10.remove(q10.last());
  IndexSet q9(q10); q9.remove(q9.last());
  std::vector<Ctxt> encrypted;
  for (const auto& input : inputs) {
    encrypted.emplace_back(publicKey);
    context.getEA().encrypt(encrypted.back(), publicKey, input);
  }
  Ctxt V(encrypted[0]); V.squareFixed(top);
  Ctxt L(encrypted[0]);
  for (std::size_t i = 1; i < encrypted.size(); ++i) {
    Ctxt square(encrypted[i]); square.squareFixed(top);
    V.addFixed(square, V.getIntFactorFixed());
    L.addFixed(encrypted[i], L.getIntFactorFixed());
  }
  V.reLinearizeFixed(top); V.modDownFixed(q10); L.modDownFixed(q10);
  // Stock correction-factor multiplication by inv2; it leaves components
  // unchanged and moves the semantic scalar into intFactor.
  V.multByConstant(97L); L.multByConstant(97L);
  V.addFixed(L, 74); // certified best explicit alignment for this route
  Ctxt x2(V); x2.squareFixed(q10); x2.reLinearizeFixed(q9);
  Ctxt x4(x2); x4.squareFixed(q9); x4.reLinearizeFixed(q9);
  std::vector<long> expected(context.getEA().size());
  for (long slot = 0; slot < context.getEA().size(); ++slot) {
    long x = 0;
    for (const auto& input : inputs)
      x += input[slot] == 1;
    expected[slot] = x * x * x * x;
  }
  return equals(decryptSlots(context, secretKey, x4), expected);
}
} // namespace

int main(int argc, char** argv)
{
  const char* output = argc > 1 ? argv[1] : "fixed-api-tests.json";
  Context context = ContextBuilder<BGV>().m(21845).p(p).r(1).bits(300).c(3).build();
  SecKey secretKey(context);
  secretKey.GenSecKey(p, 1);
  secretKey.GenKeySWmatrix(2, 1, 0, 0, p);
  const PubKey& publicKey = secretKey;
  const long slots = context.getEA().size();
  std::vector<long> aPlain(slots), bPlain(slots);
  for (long i = 0; i < slots; ++i) {
    aPlain[i] = (i % 3) - 1;
    bPlain[i] = (2 * i + 1) % 3 - 1;
  }
  Ctxt a(publicKey), b(publicKey);
  context.getEA().encrypt(a, publicKey, aPlain);
  context.getEA().encrypt(b, publicKey, bPlain);
  const IndexSet top = context.getCtxtPrimes();

  bool align = false, scalar = false, add = false, sub = false;
  bool square = false, relin = false, moddown = false;
  bool x4States = true, x4Random = false;
  bool badFactor = false, badSet = false, badRelinSet = false;
  try {
    Ctxt trial(a);
    trial.factorAlignFixed(5);
    align = trial.getIntFactorFixed() == 5 && equals(decryptSlots(context, secretKey, trial), aPlain);
    trial.scalarMulFixed(97);
    std::vector<long> expected(slots);
    for (long i = 0; i < slots; ++i)
      expected[i] = 97 * aPlain[i];
    scalar = trial.getIntFactorFixed() == 5 && equals(decryptSlots(context, secretKey, trial), expected);
  } catch (...) {}
  try {
    Ctxt plus(a), minus(a);
    plus.addFixed(b, 5);
    minus.subFixed(b, 5);
    std::vector<long> plusExpected(slots), minusExpected(slots);
    for (long i = 0; i < slots; ++i) {
      plusExpected[i] = aPlain[i] + bPlain[i];
      minusExpected[i] = aPlain[i] - bPlain[i];
    }
    add = plus.getIntFactorFixed() == 5 && equals(decryptSlots(context, secretKey, plus), plusExpected);
    sub = minus.getIntFactorFixed() == 5 && equals(decryptSlots(context, secretKey, minus), minusExpected);
  } catch (...) {}
  try {
    Ctxt squared(a);
    squared.squareFixed(top);
    square = !squared.inCanonicalForm();
    squared.reLinearizeFixed(top);
    std::vector<long> expected(slots);
    for (long i = 0; i < slots; ++i)
      expected[i] = aPlain[i] * aPlain[i];
    relin = squared.inCanonicalForm() && squared.getPrimeSet() == top &&
            equals(decryptSlots(context, secretKey, squared), expected);
  } catch (...) {}
  try {
    Ctxt down(a);
    IndexSet target(top);
    target.remove(target.last());
    down.modDownFixed(target);
    moddown = down.getPrimeSet() == target && equals(decryptSlots(context, secretKey, down), aPlain);
  } catch (...) {}
  try { Ctxt trial(a); trial.factorAlignFixed(0); } catch (...) { badFactor = true; }
  try { Ctxt trial(a); trial.modDownFixed(IndexSet()); } catch (...) { badSet = true; }
  try { Ctxt trial(a); IndexSet invalid(top); invalid.insert(context.getSpecialPrimes().first()); trial.reLinearizeFixed(invalid); } catch (...) { badRelinSet = true; }

  for (long positive = 0; positive <= K; ++positive)
    for (long negative = 0; positive + negative <= K; ++negative) {
      std::vector<std::vector<long>> inputs(K, std::vector<long>(slots));
      for (long i = 0; i < positive; ++i) inputs[i][0] = 1;
      for (long i = positive; i < positive + negative; ++i) inputs[i][0] = -1;
      x4States = x4States && runX4(context, secretKey, publicKey, inputs);
    }
  std::mt19937_64 generator(3170193ULL);
  std::vector<std::vector<long>> randomInputs(K, std::vector<long>(slots));
  for (auto& input : randomInputs)
    for (auto& coefficient : input)
      coefficient = static_cast<long>(generator() % 3) - 1;
  x4Random = runX4(context, secretKey, publicKey, randomInputs);

  const bool pass = align && scalar && add && sub && square && relin && moddown && badFactor && badSet && badRelinSet && x4States && x4Random;
  std::ofstream file(output);
  file << "{\n"
       << "  \"status\": \"" << (pass ? "PASS" : "FAIL") << "\",\n"
       << "  \"factor_align\": " << (align ? "true" : "false") << ",\n"
       << "  \"scalar_mul\": " << (scalar ? "true" : "false") << ",\n"
       << "  \"add_fixed\": " << (add ? "true" : "false") << ",\n"
       << "  \"sub_fixed\": " << (sub ? "true" : "false") << ",\n"
       << "  \"square_raw_three_component\": " << (square ? "true" : "false") << ",\n"
       << "  \"relinearize_fixed\": " << (relin ? "true" : "false") << ",\n"
       << "  \"moddown_fixed\": " << (moddown ? "true" : "false") << ",\n"
       << "  \"reject_noninvertible_factor\": " << (badFactor ? "true" : "false") << ",\n"
       << "  \"reject_empty_target\": " << (badSet ? "true" : "false") << ",\n"
       << "  \"reject_special_target\": " << (badRelinSet ? "true" : "false") << ",\n"
       << "  \"x4_66_legal_states\": " << (x4States ? "true" : "false") << ",\n"
       << "  \"x4_random_1024_slot_batch\": " << (x4Random ? "true" : "false") << "\n}\n";
  return pass ? 0 : 2;
}
