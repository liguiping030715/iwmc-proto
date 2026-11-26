#include "iwmc_he_core.hpp"

#include <NTL/BasicThreadPool.h>
#include <helib/NumbTh.h>
#include <helib/norms.h>
#include <helib/sample.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

using namespace iwmc;

namespace {

struct Sample
{
  helib::zzX raw;
  helib::zzX reduced;
  long attempts = 0;
  double canonical = 0;
  double canonical_bound = 0;
};

Sample sample_small(const helib::Context& context)
{
  const auto& palg = context.getZMStar();
  const long m = palg.getM();
  const long n = palg.getPhiM();
  const double probability = n / (2.0 * m);
  Sample result;
  result.canonical_bound = std::sqrt(n * std::log(n) / 2.0);
  do {
    helib::sampleSmall(result.raw, m, probability);
    result.reduced = result.raw;
    helib::reduceModPhimX(result.reduced, palg);
    result.canonical = helib::embeddingLargestCoeff(result.reduced, palg);
  } while (++result.attempts < 1000 && result.canonical > result.canonical_bound);
  require(result.canonical <= result.canonical_bound,
          "manual sampleSmallBounded reproduction exhausted 1000 attempts");
  return result;
}

Sample sample_gaussian(const helib::Context& context, double stdev)
{
  const auto& palg = context.getZMStar();
  const long m = palg.getM();
  const long n = palg.getPhiM();
  Sample result;
  result.canonical_bound = stdev * std::sqrt(m * std::log(n));
  do {
    helib::sampleGaussian(result.raw, m, stdev);
    result.reduced = result.raw;
    helib::reduceModPhimX(result.reduced, palg);
    result.canonical = helib::embeddingLargestCoeff(result.reduced, palg);
  } while (++result.attempts < 1000 && result.canonical > result.canonical_bound);
  require(result.canonical <= result.canonical_bound,
          "manual sampleGaussianBounded reproduction exhausted 1000 attempts");
  return result;
}

unsigned long long l2_squared(const helib::zzX& polynomial)
{
  unsigned __int128 total = 0;
  for (long i = 0; i < polynomial.length(); ++i) {
    const long long value = polynomial[i];
    total += static_cast<unsigned __int128>(value < 0 ? -value : value) *
             static_cast<unsigned long long>(value < 0 ? -value : value);
  }
  require(total <= std::numeric_limits<unsigned long long>::max(),
          "squared L2 norm does not fit uint64");
  return static_cast<unsigned long long>(total);
}

long linf(const helib::zzX& polynomial)
{
  long result = 0;
  for (long i = 0; i < polynomial.length(); ++i)
    result = std::max(result, std::abs(polynomial[i]));
  return result;
}

bool equal_poly(const helib::zzX& left, const helib::zzX& right)
{
  const long length = std::max(left.length(), right.length());
  for (long i = 0; i < length; ++i)
    if (left[i] != right[i])
      return false;
  return true;
}

} // namespace

int main(int argc, char** argv)
{
  try {
    require(argc == 4, "usage: iwmc_sampler_compare A|B repetitions output.csv");
    const std::string profile = argv[1];
    require(profile == "A" || profile == "B", "profile must be A or B");
    const long repetitions = std::stol(argv[2]);
    require(repetitions > 0, "repetitions must be positive");
    const bool large = profile == "A";
    NTL::SetNumThreads(1);
    auto context = build_context(large ? 65535 : 21845, large ? 12 : 8,
                                 large ? 494 : 300, large ? 3 : 6);
    const double stdev = NTL::to_double(context.getStdev()) *
                         std::sqrt(static_cast<double>(context.getM()));
    std::ofstream output(argv[3]);
    require(output.good(), "cannot open sampler comparison output");
    output << "profile,rep,component,seed,attempts,raw_dimension,reduced_dimension,"
              "raw_l2_squared,raw_l2,reduced_l2_squared,reduced_l2,raw_linf,"
              "reduced_linf,canonical,canonical_bound,native_crosscheck\n";
    output << std::fixed << std::setprecision(12);
    long crosschecks = 0;
    for (long rep = 0; rep < repetitions; ++rep) {
      for (long component = 0; component < 3; ++component) {
        const long seed = 202611220000L + (large ? 100000L : 0L) + 3 * rep + component;
        NTL::SetSeed(NTL::to_ZZ(seed));
        Sample sample = component == 0 ? sample_small(context) : sample_gaussian(context, stdev);
        bool native_ok = true;
        if (rep < 10) {
          NTL::SetSeed(NTL::to_ZZ(seed));
          helib::zzX native;
          if (component == 0)
            helib::sampleSmallBounded(native, context);
          else
            helib::sampleGaussianBounded(native, context, stdev);
          native_ok = equal_poly(native, sample.reduced);
          require(native_ok, "manual bounded sampler does not match native HElib output");
          ++crosschecks;
        }
        const auto raw_sq = l2_squared(sample.raw);
        const auto reduced_sq = l2_squared(sample.reduced);
        output << profile << ',' << rep << ','
               << (component == 0 ? "r" : component == 1 ? "e0" : "e1") << ','
               << seed << ',' << sample.attempts << ',' << context.getM() << ','
               << context.getPhiM() << ',' << raw_sq << ','
               << std::sqrt(static_cast<long double>(raw_sq)) << ',' << reduced_sq << ','
               << std::sqrt(static_cast<long double>(reduced_sq)) << ','
               << linf(sample.raw) << ',' << linf(sample.reduced) << ','
               << sample.canonical << ',' << sample.canonical_bound << ','
               << (rep < 10 ? (native_ok ? 1 : 0) : -1) << '\n';
      }
      if ((rep + 1) % 100 == 0)
        std::cout << "progress profile=" << profile << " completed=" << rep + 1
                  << '/' << repetitions << '\n';
    }
    require(output.good(), "sampler comparison write failed");
    std::cout << "PASS profile=" << profile << " repetitions=" << repetitions
              << " native_crosschecks=" << crosschecks << " stdev=" << stdev << '\n';
  } catch (const std::exception& error) {
    std::cerr << "ERROR " << error.what() << '\n';
    return 1;
  }
}
