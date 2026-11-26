#include "iwmc_he_core.hpp"
#include <helib/polyEval.h>
#include <NTL/BasicThreadPool.h>
#include <NTL/lzz_pX.h>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>

using namespace iwmc;
using Clock = std::chrono::steady_clock;

double seconds(Clock::time_point start)
{
  return std::chrono::duration<double>(Clock::now() - start).count();
}

// Full-interval threshold interpolation over F_65537, independently checked
// on every admissible integer before any encrypted evaluation.
NTL::ZZX threshold_polynomial(long low, long high, long threshold)
{
  NTL::zz_pPush push(65537);
  NTL::vec_zz_p x, y;
  x.SetLength(high - low + 1);
  y.SetLength(x.length());
  for (long j = 0; j < x.length(); ++j) {
    x[j] = low + j;
    y[j] = low + j >= threshold;
  }
  NTL::zz_pX polynomial;
  NTL::interpolate(polynomial, x, y);
  for (long j = 0; j < x.length(); ++j)
    require(NTL::eval(polynomial, x[j]) == y[j], "threshold interpolation mismatch");
  NTL::ZZX result;
  for (long j = 0; j <= NTL::deg(polynomial); ++j) {
    long coefficient = NTL::rep(NTL::coeff(polynomial, j));
    if (coefficient > 32768)
      coefficient -= 65537;
    NTL::SetCoeff(result, j, coefficient);
  }
  return result;
}

int main(int argc, char** argv)
{
  std::cout << std::fixed << std::setprecision(6) << std::unitbuf;
  try {
    require(argc == 4, "usage: iwmc_cross binary|prime bW M");
    const bool binary = std::string(argv[1]) == "binary";
    require(binary || std::string(argv[1]) == "prime", "invalid method");
    const long span = std::stol(argv[2]), images = std::stol(argv[3]);
    require(span == 256 || span == 2000 || span == 10000, "invalid bW");
    require(images == 1 || images == 25 || images == 146 || images == 400, "invalid M");
    NTL::SetNumThreads(1);
    const long W = span == 256 ? 64 : 200;
    const long b = span / W, a = b - 1;
    std::vector<long> weights(64, W == 64 ? 1 : 3);
    if (W == 200)
      std::fill_n(weights.begin(), 8, 4);
    const TaskConfig task(14, images, a, b, W / 2, weights);
    const long bits = binary ? (span == 256 ? 400 : span == 2000 ? 472 : 610) : 650;
    const auto setup = Clock::now();
    std::cout << "initializing method=" << argv[1] << " bW=" << span
              << " M=" << images << " bits=" << bits << '\n';
    auto context = helib::ContextBuilder<helib::BGV>()
                       .m(binary ? 65535 : 65536).p(binary ? 2 : 65537)
                       .r(binary ? task.r0 : 1).bits(bits).c(5).build();
    const double security = context.securityLevel();
    std::cout << "params method=" << argv[1] << " bW=" << span << " M=" << images
              << " d=14 K=64 W=" << W << " a=" << a << " b=" << b << " V_min=" << task.V_min
              << " bits=" << bits << " c=5 security=" << security
              << " n=" << context.getPhiM() << " slots=" << context.getEA().size() << '\n';
    require(security >= 128, "security estimate below 128");
    helib::SecKey key(context);
    key.GenSecKey(0, 2);
    const helib::PubKey public_key(key);
    const auto& ea = context.getEA();
    NTL::ZZX ratio_poly, coverage_poly;
    if (!binary) {
      ratio_poly = threshold_polynomial(-a * W, (b - a) * W, 0);
      coverage_poly = threshold_polynomial(0, W, task.V_min);
    }
    auto decode_context = helib::ContextBuilder<helib::BGV>().m(context.getM())
                              .p(binary ? 2 : 65537).r(1).buildModChain(false).build();
    const auto labels = random_labels(task, task.active_slots(), 20261121);
    const auto expected = eval_plaintext(task, labels, task.active_slots());
    std::cout << "setup_s=" << seconds(setup) << " ratio_degree=" << NTL::deg(ratio_poly) << '\n';
    double client_s = 0, aggregate_s = 0, decision_s = 0;
    long min_capacity = 1000000, matched = 0;
    const long slots = ea.size();
    for (long offset = 0; offset < task.active_slots(); offset += slots) {
      const auto client_start = Clock::now();
      std::vector<helib::Ctxt> inputs;
      for (long i = 0; i < task.K; ++i) {
        std::vector<long> row(slots, 0);
        for (long j = 0; j < slots && offset + j < task.active_slots(); ++j)
          row[j] = residue(labels[i][offset + j], binary ? modulus(task.r0) : 65537);
        inputs.emplace_back(public_key);
        ea.encrypt(inputs.back(), public_key, row);
      }
      client_s += seconds(client_start);
      const auto aggregate_start = Clock::now();
      auto totals = weighted_totals(task, inputs, [](auto, const auto&) {});
      aggregate_s += seconds(aggregate_start);
      const auto decision_start = Clock::now();
      auto result = totals.V;
      if (binary) {
        auto score = proportional_numerator(task, totals);
        finish_proportion(task, score);
        align_thresholds(task, score, totals.V);
        auto ratio = extract_msb(score, task.r);
        auto coverage = extract_msb(totals.V, task.r_V);
        result = bit_and(std::move(ratio), coverage);
      } else {
        auto score = totals.L;
        score += totals.V;
        score.multByConstant(NTL::ZZ(32769)); // inverse of two mod 65537
        score.multByConstant(NTL::ZZ(b));
        auto sub = totals.V;
        sub.multByConstant(NTL::ZZ(-a));
        score += sub;
        helib::Ctxt ratio(public_key), coverage(public_key);
        helib::polyEval(ratio, ratio_poly, score);
        helib::polyEval(coverage, coverage_poly, totals.V);
        ratio.multiplyBy(coverage);
        result = ratio;
      }
      decision_s += seconds(decision_start);
      min_capacity = std::min(min_capacity, result.bitCapacity());
      NTL::ZZX decrypted;
      key.Decrypt(decrypted, result);
      std::vector<NTL::ZZX> decoded;
      decode_context.getEA().decode(decoded, decrypted);
      for (long j = 0; j < slots; ++j) {
        require(NTL::deg(decoded[j]) <= 0, "nonconstant output slot");
        const long want = offset + j < task.active_slots() ? expected[offset + j].I : 0;
        require(NTL::ConstTerm(decoded[j]) == want, "cross benchmark oracle mismatch");
        ++matched;
      }
    }
    std::cout << "PASS client_s=" << client_s << " aggregate_s=" << aggregate_s
              << " decision_s=" << decision_s << " server_s=" << aggregate_s + decision_s
              << " client_plus_server_s=" << client_s + aggregate_s + decision_s
              << " min_capacity=" << min_capacity << " matched=" << matched << '\n';
  } catch (const std::exception& error) {
    std::cerr << "ERROR " << error.what() << '\n';
    return 1;
  }
}
