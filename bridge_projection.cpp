#include "iwmc_he_core.hpp"
#include <NTL/BasicThreadPool.h>
#include <NTL/lzz_pX.h>
#include <helib/sample.h>
#include <cmath>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace iwmc;
using Clock = std::chrono::steady_clock;

double elapsed(Clock::time_point start)
{
  return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

long centered(__int128 value, long q)
{
  value %= q;
  if (value < 0)
    value += q;
  if (2 * value > q)
    value -= q;
  return static_cast<long>(value);
}

NTL::zz_p dot(const NTL::vec_zz_p& a, const NTL::vec_zz_p& b)
{
  NTL::zz_p result;
  NTL::InnerProduct(result, a, b);
  return result;
}

int main(int argc, char** argv)
{
  std::cout << std::fixed << std::setprecision(6) << std::unitbuf;
  try {
    require(argc == 4, "usage: iwmc_projection export|matrix|sample|bench A|B output-directory");
    const bool large = std::string(argv[2]) == "A";
    require(large || std::string(argv[2]) == "B", "invalid profile");
    NTL::SetNumThreads(1);
    auto context = build_context(large ? 65535 : 21845, large ? 12 : 8,
                                 large ? 494 : 300, large ? 3 : 6);
    const long n = context.getPhiM(), slots = context.getEA().size();
    const long t = modulus(context.getR());
    const std::string directory = argv[3];
    if (std::string(argv[1]) == "sample") {
      // Same context-aware samplers as fresh public-key BGV encryption.
      // Observations are diagnostics, never security bounds.
      NTL::SetSeed(NTL::to_ZZ(20261121));
      const double sd = NTL::to_double(context.getStdev()) * std::sqrt(context.getM());
      std::ofstream stream(directory + "/sampling-" + argv[2] + ".csv");
      require(stream.good(), "cannot open sampling output");
      stream << "profile,rep,component,raw_gaussian_stdev,coefficient_l2_squared,coefficient_l2,coefficient_linf,canonical_bound\n";
      stream << std::fixed << std::setprecision(9);
      for (long rep = 0; rep < 10; ++rep) {
        for (long component = 0; component < 3; ++component) {
          helib::zzX polynomial;
          const double canonical_bound = component == 0 ?
              helib::sampleSmallBounded(polynomial, context) :
              helib::sampleGaussianBounded(polynomial, context, sd);
          long long sum = 0;
          long largest = 0;
          for (long j = 0; j < polynomial.length(); ++j) {
            const long x = polynomial[j];
            sum += static_cast<long long>(x) * x;
            largest = std::max(largest, std::abs(x));
          }
          stream << argv[2] << ',' << rep << ',' << (component == 0 ? "r" : component == 1 ? "e0" : "e1")
                 << ',' << (component == 0 ? 0 : sd) << ',' << sum << ','
                 << std::sqrt(static_cast<double>(sum)) << ',' << largest << ','
                 << canonical_bound << '\n';
        }
      }
      std::cout << "sampling profile=" << argv[2] << " raw_gaussian_sd=" << sd
                << " reps=10 observations_only=1\n";
      return 0;
    }
    if (std::string(argv[1]) == "export") {
      helib::SecKey key(context);
      key.GenSecKey(0, 1);
      const helib::PubKey public_key(key);
      std::ofstream stream(directory + "/pk-" + argv[2] + ".json");
      require(stream.good(), "cannot open public key output");
      public_key.writeToJSON(stream);
      return 0;
    }
    const bool matrix_only = std::string(argv[1]) == "matrix";
    require(matrix_only || std::string(argv[1]) == "bench", "invalid mode");
    std::vector<NTL::ZZX> pk;
    for (long b = 0; !matrix_only && b < 2; ++b) {
      std::ifstream stream(directory + "/pk-" + argv[2] + "-" + std::to_string(b) + ".json");
      require(stream.good(), "cannot open public key component");
      auto dcrt = helib::DoubleCRT::readFromJSON(stream, context);
      NTL::ZZX polynomial;
      dcrt.toPoly(polynomial);
      pk.push_back(std::move(polynomial));
    }
    const auto setup = Clock::now();
    std::vector<std::int16_t> matrix(n * slots);
    std::vector<long> unit(slots, 0), row_positive(n), row_negative(n);
    NTL::ZZX encoded;
    for (long col = 0; col < slots; ++col) {
      unit[col] = 1;
      context.getEA().encode(encoded, unit);
      for (long j = 0; j < n; ++j) {
        long coefficient = residue(NTL::conv<long>(NTL::coeff(encoded, j)), t);
        if (coefficient >= t / 2)
          coefficient -= t;
        matrix[col * n + j] = coefficient;
        row_positive[j] += std::max(0L, coefficient);
        row_negative[j] += std::max(0L, -coefficient);
      }
      unit[col] = 0;
    }
    long ternary_bound = 0, binary_bound = 0;
    for (long j = 0; j < n; ++j) {
      ternary_bound = std::max(ternary_bound,
                              (row_positive[j] + row_negative[j] + t / 2) / t);
      binary_bound = std::max(binary_bound, (row_positive[j] + t / 2) / t);
      // floor((-N+t/2)/t), including the asymmetric half-open lift.
      const long negative = row_negative[j] > t / 2 ?
                                (row_negative[j] - t / 2 + t - 1) / t : 0;
      binary_bound = std::max(binary_bound, negative);
    }
    std::cout << "encoding profile=" << argv[2] << " n=" << n << " slots=" << slots
              << " matrix_bytes=" << matrix.size() * sizeof(matrix.front())
              << " setup_ms=" << elapsed(setup) << " ternary_u=" << ternary_bound
              << " binary_u=" << binary_bound << " transpose_method=exact_dense_centered_lift\n";
    if (matrix_only) {
      std::ofstream output(directory + "/E-" + argv[2] + ".i16", std::ios::binary);
      require(output.good(), "cannot open matrix output");
      output.write(reinterpret_cast<const char*>(matrix.data()),
                   static_cast<std::streamsize>(matrix.size() * sizeof(matrix.front())));
      require(output.good(), "matrix write failed");
      return 0;
    }
    std::mt19937_64 random(20261121);
    std::vector<long> labels(slots), ez(n, 0);
    for (long col = 0; col < slots; ++col) {
      labels[col] = static_cast<long>(random() % 3) - 1;
      for (long j = 0; j < n; ++j)
        ez[j] += labels[col] * matrix[col * n + j];
    }
    for (long index : context.getCtxtPrimes()) {
      const long q = context.ithPrime(index);
      NTL::zz_pPush push(q);
      NTL::zz_pX f, g[2];
      NTL::conv(f, context.getZMStar().getPhimX());
      NTL::zz_pXModulus modulus_f(f);
      for (long b = 0; b < 2; ++b)
        NTL::conv(g[b], pk[b]);
      NTL::zz_pXMultiplier multiplier0(g[0], modulus_f), multiplier1(g[1], modulus_f);
      NTL::zz_pX r;
      for (long j = 0; j < n; ++j)
        NTL::SetCoeff(r, j, static_cast<long>(random() % 3) - 1);
      NTL::vec_zz_p r_vector;
      r_vector.SetLength(n);
      for (long j = 0; j < n; ++j)
        r_vector[j] = NTL::coeff(r, j);
      NTL::zz_pX products[2];
      NTL::MulMod(products[0], r, multiplier0, modulus_f);
      NTL::MulMod(products[1], r, multiplier1, modulus_f);
      for (long repetition = 0; repetition < 3; ++repetition) {
        NTL::vec_zz_p alpha[2], weights[2];
        for (long b = 0; b < 2; ++b) {
          alpha[b].SetLength(n);
          std::uniform_int_distribution<long> uniform(0, q - 1);
          for (long j = 0; j < n; ++j)
            alpha[b][j] = uniform(random);
        }
        auto start = Clock::now();
        NTL::UpdateMap(weights[0], alpha[0], multiplier0, modulus_f);
        const double pk0_ms = elapsed(start);
        start = Clock::now();
        NTL::UpdateMap(weights[1], alpha[1], multiplier1, modulus_f);
        const double pk1_ms = elapsed(start);
        for (long b = 0; b < 2; ++b)
          require(dot(weights[b], r_vector) == NTL::project(alpha[b], products[b]),
                  "public key transpose bilinear identity failed");
        std::vector<long> alpha_center(n), projected(slots);
        for (long j = 0; j < n; ++j)
          alpha_center[j] = centered(NTL::rep(alpha[0][j]), q);
        start = Clock::now();
        for (long col = 0; col < slots; ++col) {
          __int128 sum = 0;
          for (long j = 0; j < n; ++j)
            sum += static_cast<__int128>(matrix[col * n + j]) * alpha_center[j];
          projected[col] = centered(sum, q);
        }
        const double encoding_ms = elapsed(start);
        __int128 left = 0, right = 0;
        for (long col = 0; col < slots; ++col)
          left += static_cast<__int128>(projected[col]) * labels[col];
        for (long j = 0; j < n; ++j)
          right += static_cast<__int128>(alpha_center[j]) * ez[j];
        require(centered(left - right, q) == 0, "encoding transpose bilinear identity failed");
        start = Clock::now();
        std::vector<long> error_weights(n);
        for (long j = 0; j < n; ++j)
          error_weights[j] = centered(static_cast<__int128>(t) * alpha_center[j], q);
        const double error_ms = elapsed(start);
        std::cout << "projection profile=" << argv[2] << " q=" << q << " repetition=" << repetition
                  << " pk0_ms=" << pk0_ms << " pk1_ms=" << pk1_ms
                  << " E_ms=" << encoding_ms << " error_center_ms=" << error_ms
                  << " PASS=1\n";
      }
    }
  } catch (const std::exception& error) {
    std::cerr << "ERROR " << error.what() << '\n';
    return 1;
  }
}
