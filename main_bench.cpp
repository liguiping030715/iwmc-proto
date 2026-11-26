#include "iwmc_he_core.hpp"

#include <NTL/BasicThreadPool.h>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <type_traits>
#include <helib/norms.h>

namespace {

using namespace iwmc;
using Clock = std::chrono::steady_clock;

template<class Function>
auto ms(double& elapsed, Function&& function)
{
  const auto start = Clock::now();
  if constexpr (std::is_void_v<decltype(function())>) {
    function();
    elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
  } else {
    auto result = function();
    elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    return result;
  }
}

struct Observation
{
  long min_capacity;
  long ptxt_space;
  long min_primes;
  long max_primes;
  long count;
  double q_bits;
  helib::IndexSet primes;
};

class NoiseLog
{
  std::vector<std::pair<std::string_view, Observation>> stages;

public:
  void sample(std::string_view stage, const helib::Ctxt& ct)
  {
    const long capacity = ct.bitCapacity();
    const long primes = ct.getPrimeSet().card();
    for (auto& [name, observed] : stages) {
      if (name != stage)
        continue;
      require(observed.ptxt_space == ct.getPtxtSpace(), "unexpected plaintext modulus change");
      observed.min_capacity = std::min(observed.min_capacity, capacity);
      observed.min_primes = std::min(observed.min_primes, primes);
      observed.max_primes = std::max(observed.max_primes, primes);
      ++observed.count;
      return;
    }
    stages.push_back({stage, {capacity, ct.getPtxtSpace(), primes, primes, 1,
                              ct.getContext().logOfProduct(ct.getPrimeSet()) / std::log(2.0),
                              ct.getPrimeSet()}});
  }

  void print() const
  {
    for (const auto& [name, observed] : stages)
      std::cout << "noise stage=" << name << " min_bitCapacity=" << observed.min_capacity
                << " ptxtSpace=" << observed.ptxt_space << " min_primes=" << observed.min_primes
                << " max_primes=" << observed.max_primes << " samples=" << observed.count
                << " first_Q_bits=" << observed.q_bits << " first_primeSet=" << observed.primes << '\n';
  }
};

void inject_fresh_raw_error(helib::Ctxt& ct, const NTL::ZZX& error)
{
  // addConstant(DoubleCRT) internally multiplies by the BGV plaintext factor.
  // Cancel it modulo Q so the actual addition to c0 is exactly error.
  const auto& context = ct.getContext();
  const long t = ct.getPtxtSpace();
  const auto Q = context.productOfPrimes(ct.getPrimeSet());
  // Called immediately after public-key encryption, whose intFactor is one.
  long factor = NTL::rem(Q, t);
  if (factor > t / 2)
    factor -= t;
  helib::DoubleCRT added(error, context, ct.getPrimeSet());
  added *= NTL::InvMod(NTL::ZZ(factor), Q);
  const double norm = NTL::to_double(helib::embeddingLargestCoeff(error, context.getZMStar()));
  ct.addConstant(added, norm / std::abs(factor));
}

NTL::ZZX phase_optimal_l2_error(const helib::Context& context,
                                long plaintext_modulus,
                                long l2_bound,
                                bool pre_reduction)
{
  const long m = context.getM();
  const long n = pre_reduction ? m : context.getPhiM();
  const long double pi = std::acos(-1.0L);
  long best_k = 1;
  long double best_abs_sum = -1;
  long double best_re = 0, best_im = 0;
  for (long k = 1; k < m; ++k) {
    if (std::gcd(k, m) != 1)
      continue;
    const long double x = 4 * pi * k / m;
    const long double denominator = std::sin(x / 2);
    const long double magnitude = std::abs(std::sin(n * x / 2) / denominator);
    if (magnitude <= best_abs_sum)
      continue;
    const long double phase = (n - 1) * x / 2;
    best_abs_sum = magnitude;
    best_re = magnitude * std::cos(phase);
    best_im = magnitude * std::sin(phase);
    // sin(nx/2)/sin(x/2) may be negative; restore its sign.
    if (std::sin(n * x / 2) / denominator < 0) {
      best_re = -best_re;
      best_im = -best_im;
    }
    best_k = k;
  }
  const long double lambda = (n + best_abs_sum) / 2;
  const long double phi = std::atan2(best_im, best_re) / 2;
  const long double scale = l2_bound / std::sqrt(lambda);
  NTL::ZZX error;
  unsigned __int128 norm_squared = 0;
  long double embedded_re = 0, embedded_im = 0;
  for (long j = 0; j < n; ++j) {
    const long double theta = 2 * pi * best_k * j / m;
    const long double target = scale * std::cos(theta - phi);
    const long coefficient = target >= 0 ? std::floor(target) : std::ceil(target);
    norm_squared += static_cast<unsigned __int128>(std::abs(coefficient)) *
                    static_cast<unsigned long long>(std::abs(coefficient));
    embedded_re += coefficient * std::cos(theta);
    embedded_im += coefficient * std::sin(theta);
    NTL::SetCoeff(error, j, NTL::ZZ(plaintext_modulus) * coefficient);
  }
  const unsigned __int128 limit = static_cast<unsigned __int128>(l2_bound) * l2_bound;
  require(norm_squared <= limit, "phase-optimal integer vector exceeds requested L2 bound");
  const long double achieved = std::sqrt(embedded_re * embedded_re + embedded_im * embedded_im);
  std::cout << "phase_vector mode=l2_operator profile_m=" << m << " primitive_k=" << best_k
            << " witness_model=" << (pre_reduction ? "pre_reduction" : "post_reduction")
            << " witness_dimension=" << n
            << " requested_l2=" << l2_bound
            << " actual_l2=" << std::sqrt(static_cast<long double>(norm_squared))
            << " operator_upper=" << std::sqrt(lambda) * l2_bound
            << " achieved_embedding=" << achieved
            << " achieved_over_cauchy=" << achieved / (std::sqrt(static_cast<long double>(n)) * l2_bound)
            << '\n';
  if (pre_reduction)
    NTL::rem(error, error, context.getZMStar().getPhimX());
  return error;
}

class Decoder
{
  const helib::SecKey& key;
  std::map<long, std::unique_ptr<helib::Context>> decoders;

public:
  explicit Decoder(const helib::SecKey& secret_key) : key(secret_key) {}

  std::vector<long> decode(const helib::Ctxt& ct)
  {
    NTL::ZZX polynomial;
    key.Decrypt(polynomial, ct);
    const auto& context = key.getContext();
    const long width = ct.effectiveR();
    const helib::EncryptedArray* ea = &context.getEA();
    if (width != context.getR()) {
      auto& decoder = decoders[width];
      if (!decoder) {
        decoder.reset(helib::ContextBuilder<helib::BGV>()
                          .m(context.getM()).p(2).r(width).buildModChain(false).buildPtr());
        require(decoder->getEA().size() == ea->size(), "decoder has different slot count");
      }
      ea = &decoder->getEA();
    }
    std::vector<NTL::ZZX> slots;
    ea->decode(slots, polynomial);
    std::vector<long> result;
    result.reserve(slots.size());
    for (std::size_t i = 0; i < slots.size(); ++i) {
      if (NTL::deg(slots[i]) > 0)
        throw std::runtime_error("nonconstant plaintext in slot " + std::to_string(i));
      result.push_back(residue(NTL::conv<long>(NTL::ConstTerm(slots[i])), ct.getPtxtSpace()));
    }
    return result;
  }
};

template<class Expected>
void check_slots(Decoder& decoder, std::string_view stage, const helib::Ctxt& ct,
                 long expected_count, Expected&& expected)
{
  const auto actual = decoder.decode(ct);
  require(actual.size() == static_cast<std::size_t>(expected_count), "decoder slot count mismatch");
  for (long i = 0; i < expected_count; ++i) {
    const long want = residue(expected(i), ct.getPtxtSpace());
    if (actual[i] != want)
      throw std::runtime_error(std::string(stage) + " slot " + std::to_string(i) +
                               " expected " + std::to_string(want) + " got " +
                               std::to_string(actual[i]));
  }
}

struct Params
{
  long m, slots, bits, columns;
};

enum class Variant { Baseline, Optimized, Paired };

class BenchSession
{
  helib::Context context;
  helib::SecKey key;
  Decoder decoder;
  std::optional<helib::PubKey> public_key;

public:
  BenchSession(const TaskConfig& task, const Params& params) :
      context(build_context(params.m, task.r0, params.bits, params.columns)),
      key(context), decoder(key)
  {
    require(context.getEA().size() == params.slots, "unexpected slot count");
    double key_ms;
    // Degree two is sufficient for all multiplications in this circuit.
    ms(key_ms, [&] { key.GenSecKey(0, 2); });
    // Take a public-key copy so virtual Encrypt calls use public-key encryption.
    public_key.emplace(key);
    const auto& primes = context.getCtxtPrimes();
    const auto& special = context.getSpecialPrimes();
    std::cout << "params m=" << params.m << " nslots=" << params.slots
              << " bits=" << params.bits << " c=" << params.columns
              << " Q_bits=" << context.logOfProduct(primes) / std::log(2.0)
              << " QP_bits=" << context.logOfProduct(primes | special) / std::log(2.0)
              << " securityLevel=" << context.securityLevel() << " key_ms=" << key_ms << '\n';
    for (const auto& group : {std::make_pair("ctxt", primes),
                             std::make_pair("special", special)}) {
      for (long index : group.second) {
        const long prime = context.ithPrime(index);
        std::cout << "rns group=" << group.first << " index=" << index << " prime=" << prime
                  << " bit_length=" << NTL::NumBits(prime)
                  << " log2=" << std::setprecision(9) << std::log2(static_cast<double>(prime))
                  << std::setprecision(3) << '\n';
      }
    }
  }

  void run(std::string_view name, const TaskConfig& task, const Labels& labels,
           bool check_intermediates, Variant variant, bool optimized_first = false,
           long malicious_bound = 0, bool phase_aligned = false,
           long malicious_l2_bound = 0, bool phase_optimal = false,
           bool phase_pre_reduction = false)
  {
    const auto& ea = context.getEA();
    const long nslots = ea.size();
    const auto expected = eval_plaintext(task, labels, nslots);
    require(task.r0 == context.getR(), "task plaintext modulus differs from context");
    std::cout << "case=" << name << " K=" << task.K << " W=" << task.W
              << " V_min=" << task.V_min << " rho=" << task.a << '/' << task.b
              << " d=" << task.d << " M=" << task.M << " active=" << task.active_slots()
              << " r=" << task.r << " r_V=" << task.r_V << " r0=" << task.r0
              << " malicious_bound=" << malicious_bound
              << " malicious_l2_bound=" << malicious_l2_bound
              << " injection=" << (phase_optimal ? "l2_operator" :
                                     phase_aligned ? "cosine_phase" : "random_signs") << '\n';

    NoiseLog noise;
    const auto observe = [&](std::string_view stage, const helib::Ctxt& ct) {
      noise.sample(stage, ct);
    };
    const auto check = [&](std::string_view stage, const helib::Ctxt& ct, auto&& oracle) {
      if (check_intermediates)
        check_slots(decoder, stage, ct, nslots, oracle);
    };
    std::string_view current_stage = "encrypt";
    try {
      std::vector<helib::Ctxt> encrypted;
      encrypted.reserve(task.K);
      require(malicious_bound == 0 || malicious_l2_bound == 0,
              "choose either --mal-bound or --mal-l2-bound");
      require(!phase_optimal || malicious_l2_bound > 0,
              "--phase-optimal requires --mal-l2-bound");
      require(!phase_pre_reduction || phase_optimal,
              "--phase-pre requires --phase-optimal");
      const auto optimal_error = malicious_l2_bound > 0 ?
          std::optional<NTL::ZZX>(phase_optimal_l2_error(
              context, modulus(task.r0), malicious_l2_bound,
              phase_pre_reduction)) : std::nullopt;
      double encode_ms = 0, encrypt_ms = 0;
      for (const auto& row : labels) {
        double encoded_ms, encrypted_ms;
        helib::EncodedPtxt plaintext;
        ms(encoded_ms, [&] { ea.encode(plaintext, encode_labels(row, modulus(task.r0))); });
        encrypted.emplace_back(*public_key);
        ms(encrypted_ms, [&] { public_key->Encrypt(encrypted.back(), plaintext); });
        if (malicious_bound > 0 || optimal_error) {
          NTL::ZZX error = optimal_error ? *optimal_error : NTL::ZZX();
          std::mt19937_64 rng(20261121 + encrypted.size());
          if (!optimal_error)
            for (long j = 0; j < context.getPhiM(); ++j)
              NTL::SetCoeff(error, j, NTL::ZZ(modulus(task.r0)) *
                  ((phase_aligned ? std::cos(2 * std::acos(-1.0) * j / context.getM()) >= 0
                                  : rng() % 2 != 0) ? malicious_bound : -malicious_bound));
          inject_fresh_raw_error(encrypted.back(), error);
          NTL::ZZX check_plain;
          key.Decrypt(check_plain, encrypted.back());
          NTL::ZZX original_plain;
          ea.encode(original_plain, encode_labels(row, modulus(task.r0)));
          const NTL::ZZX difference = check_plain - original_plain;
          for (long j = 0; j < context.getPhiM(); ++j)
            require(residue(NTL::conv<long>(NTL::coeff(difference, j)),
                            modulus(task.r0)) == 0, "noise injection changed plaintext");
        }
        encode_ms += encoded_ms;
        encrypt_ms += encrypted_ms;
        observe("input", encrypted.back());
      }
      check("input", encrypted.front(), [&](long i) { return labels.front()[i]; });
      const auto input_noise = noise;
      const auto evaluate = [&](bool optimized) {
        noise = input_noise;
        evaluate_case(name, task, expected, encrypted, check, observe, noise, current_stage,
                      encode_ms, encrypt_ms, optimized);
      };
      if (variant == Variant::Paired) {
        evaluate(optimized_first);
        evaluate(!optimized_first);
      } else {
        evaluate(variant == Variant::Optimized);
      }
    } catch (...) {
      std::cerr << "failed case=" << name << " at stage=" << current_stage << '\n';
      noise.print();
      throw;
    }
  }

  void check_binary_msb()
  {
    const auto& ea = context.getEA();
    std::vector<long> residues(ea.size());
    for (long i = 0; i < ea.size(); ++i)
      residues[i] = i % modulus(context.getR());
    helib::Ctxt encrypted(*public_key);
    ea.encrypt(encrypted, *public_key, residues);
    for (long width = 1; width <= context.getR(); ++width) {
      auto input = encrypted;
      input.reducePtxtSpace(modulus(width));
      const auto msb = extractMSB_mod2r(input, width);
      check_slots(decoder, "binary_msb", msb, ea.size(), [&](long i) {
        return residue(residues[i], modulus(width)) >> (width - 1);
      });
      std::cout << "PASS primitive=binary_msb width=" << width << " matched=" << ea.size() << '\n';
    }
  }

private:
  template<class Check, class Observe>
  void evaluate_case(std::string_view name, const TaskConfig& task,
                     const std::vector<Plaintext>& expected,
                     const std::vector<helib::Ctxt>& encrypted, const Check& check,
                     const Observe& observe, const NoiseLog& noise,
                     std::string_view& current_stage, double encode_ms, double encrypt_ms,
                     bool optimized)
  {
    const long nslots = context.getEA().size();
    const auto extractor_squares = msb_square_count(task.r, optimized) +
                                   msb_square_count(task.r_V, optimized);
    const char* variant = optimized ? "optimized" : "baseline";
    std::cout << "variant=" << variant << " extractor_cc_mults=" << extractor_squares
              << " total_cc_mults=" << task.K + extractor_squares + 1
              << " aggregate_relinearizations=" << (optimized ? 1 : task.K) << '\n';
    double square_aggregate_ms, score_ms, align_ms;
    double msb_S_ms, msb_V_ms, and_ms;
    current_stage = "square_aggregate";
    auto totals = ms(square_aggregate_ms, [&] {
      return weighted_totals(task, encrypted, observe, optimized);
    });
    observe("V", totals.V);
    observe("L", totals.L);
    check("V", totals.V, [&](long i) { return expected[i].V; });
    check("L", totals.L, [&](long i) { return 2 * expected[i].H - expected[i].V; });

    current_stage = "score";
    double numerator_ms, divide_ms;
    auto score = ms(numerator_ms, [&] { return proportional_numerator(task, totals); });
    observe(task.b % 2 == 0 ? "S_numerator" : "2S_before_division", score);
    check("score_numerator", score, [&](long i) { return (1 + task.b % 2) * expected[i].S; });
    current_stage = "finish_proportion";
    ms(divide_ms, [&] { finish_proportion(task, score); });
    score_ms = numerator_ms + divide_ms;
    observe("S", score);
    check("S", score, [&](long i) { return expected[i].S; });

    current_stage = "align";
    ms(align_ms, [&] { align_thresholds(task, score, totals.V); });
    observe("S_aligned", score);
    observe("V_aligned", totals.V);
    check("S_aligned", score, [&](long i) { return expected[i].S + modulus(task.r - 1); });
    check("V_aligned", totals.V, [&](long i) {
      return expected[i].V - task.V_min + modulus(task.r_V - 1);
    });

    current_stage = "msb_S";
    auto ratio = ms(msb_S_ms, [&] { return extract_msb(score, task.r, optimized); });
    observe("I_S", ratio);
    check("I_S", ratio, [&](long i) { return expected[i].S >= 0; });
    current_stage = "msb_V";
    auto coverage = ms(msb_V_ms, [&] { return extract_msb(totals.V, task.r_V, optimized); });
    observe("I_V", coverage);
    check("I_V", coverage, [&](long i) { return expected[i].V >= task.V_min; });

    current_stage = "and";
    const auto output = ms(and_ms, [&] { return bit_and(std::move(ratio), coverage); });
    observe("output", output);
    current_stage = "check_output";
    check_slots(decoder, current_stage, output, nslots, [&](long i) { return expected[i].I; });
    NTL::ZZX plaintext, phase;
    key.Decrypt(plaintext, output, phase);
    const auto Q = context.productOfPrimes(output.getPrimeSet());
    NTL::ZZ phase_inf(0), error_inf(0);
    for (long j = 0; j < context.getPhiM(); ++j) {
      NTL::ZZ v = NTL::coeff(phase, j) % Q;
      if (v < 0)
        v += Q;
      if (2 * v > Q)
        v -= Q;
      const NTL::ZZ difference = v - NTL::coeff(plaintext, j);
      require(!NTL::IsOdd(difference), "phase residual is not divisible by two");
      phase_inf = std::max(phase_inf, NTL::abs(v));
      error_inf = std::max(error_inf, NTL::abs(difference / 2));
    }
    const double coefficient_margin = error_inf == 0 ? INFINITY :
        (NTL::log(Q) - NTL::log(error_inf)) / std::log(2.0);
    std::cout << "real_noise phase_inf=" << phase_inf << " proxy_floor_phase_over_2="
              << phase_inf / 2 << " true_error_inf=" << error_inf
              << " Q=" << Q << " coefficient_margin_bits=" << coefficient_margin
              << " empirical_threshold_bits=" << (task.K == 64 ? 57.3 : 54.1)
              << " empirical_pass=" << (coefficient_margin > (task.K == 64 ? 57.3 : 54.1))
              << '\n';
    // Uniform coefficient flooding needs a whole-vector distance bound.
    // A conservative union bound adds log2(n), beyond a per-coefficient bound.
    std::cout << "flood_budget lambda=40 dimension=" << context.getPhiM()
              << " parties=" << task.K
              << " status=requires_distribution_and_vector_distance_proof\n";

    noise.print();
    const double encode_encrypt_ms = encode_ms + encrypt_ms;
    const double server_ms = square_aggregate_ms + score_ms + align_ms + msb_S_ms + msb_V_ms + and_ms;
    std::cout << "timing encode_batch_ms=" << encode_ms
              << " encrypt_batch_ms=" << encrypt_ms
              << " encrypt_per_party_ms=" << encrypt_ms / task.K
              << " encode_encrypt_batch_ms=" << encode_encrypt_ms
              << " encode_encrypt_per_party_ms=" << encode_encrypt_ms / task.K
              << " square_aggregate_ms=" << square_aggregate_ms << " score_ms=" << score_ms
              << " finish_proportion_ms=" << divide_ms
              << " align_ms=" << align_ms << " msb_S_ms=" << msb_S_ms << " msb_V_ms=" << msb_V_ms
              << " and_ms=" << and_ms << " server_ms=" << server_ms
              << " server_per_image_ms=" << server_ms / task.M
              << " encode_encrypt_plus_server_per_image_ms=" << (encode_encrypt_ms + server_ms) / task.M
              << " final_bitCapacity=" << output.bitCapacity() << '\n';
    const auto pass = std::count_if(expected.begin(), expected.end(), [](const auto& x) {
      return x.I == 1;
    });
    std::cout << "PASS case=" << name << " variant=" << variant << " matched=" << nslots
              << " pass_slots=" << pass << '\n';
  }
};

void check_fixture(std::string_view name, const TaskConfig& task, const Labels& labels,
                   const std::vector<Plaintext>& expected)
{
  const auto result = eval_plaintext(task, labels, static_cast<long>(labels.front().size()));
  require(expected.size() == static_cast<std::size_t>(task.active_slots()), "fixture size mismatch");
  for (std::size_t i = 0; i < expected.size(); ++i) {
    const auto& actual = result[i];
    const auto& want = expected[i];
    require(actual.V == want.V && actual.H == want.H && actual.S == want.S && actual.I == want.I,
            std::string(name) + " oracle mismatch at slot " + std::to_string(i));
  }
  std::cout << "PASS oracle=" << name << '\n';
}

void run_checks(bool plaintext_only, long bits, long columns, std::uint64_t seed, Variant variant,
                long malicious_bound, bool phase_aligned)
{
  const Params params{21845, 1024, bits, columns};
  const TaskConfig hospital(4, 1, 3, 4, 5, {3, 2, 2, 1, 1});
  const auto hospital_rows = hospital_labels(params.slots);
  check_fixture("hospital", hospital, hospital_rows,
                {{8, 6, 0, 1}, {6, 6, 6, 1}, {3, 3, 3, 0}, {8, 5, -4, 0}});

  const TaskConfig edges(7, 1, 2, 3, 2, {1, 1, 1, 1});
  const auto edge_rows = fixture(params.slots, {{0, 1, 1, 1, 1, -1, 1},
                                               {0, 1, 0, 1, -1, -1, 1},
                                               {0, 0, 0, -1, 0, -1, 1},
                                               {0, 0, 0, 0, 0, -1, 1}});
  // Missing, V=V_min, V=V_min-1, S=0, S=-1, all negative, all positive.
  check_fixture("edges", edges, edge_rows,
                {{0, 0, 0, 0}, {2, 2, 2, 1}, {1, 1, 1, 0}, {3, 2, 0, 1},
                 {2, 1, -1, 0}, {4, 0, -8, 0}, {4, 4, 4, 1}});
  require(edges.a * edges.W == modulus(edges.r - 1), "fixture must hit the signed lower endpoint");

  const TaskConfig odd(1000, 1, 4, 5, 5, hospital.w);
  require(hospital.r == 6 && hospital.r_V == 4 && odd.r == 7 && odd.r0 == 8,
          "hospital widths disagree with hand calculation");
  if (plaintext_only)
    return;

  BenchSession(hospital, params).run("hospital", hospital, hospital_rows, true, variant,
                                    false, malicious_bound, phase_aligned);
  {
    BenchSession session(odd, params);
    session.run("odd_1000", odd, random_labels(odd, params.slots, seed), true, variant,
                false, malicious_bound, phase_aligned);
    session.check_binary_msb();
  }
  BenchSession(edges, params).run("edges", edges, edge_rows, true, variant,
                                 false, malicious_bound, phase_aligned);
}

void run_bench(char profile, bool probe, long bits_override, long columns,
               long repeats, std::uint64_t seed, Variant variant, long malicious_bound,
               bool phase_aligned, long malicious_l2_bound, bool phase_optimal,
               bool phase_pre_reduction, bool params_only)
{
  const bool large = profile == 'A';
  // Phase-aligned stress calibration. Explicit CLI overrides preserve older runs.
  const long default_bits = large ? 494 : 300;
  const Params params{large ? 65535 : 21845, large ? 2048 : 1024,
                      bits_override > 0 ? bits_override : default_bits,
                      columns > 0 ? columns : (large ? 3 : 6)};
  std::vector<long> weights(large ? 64 : 10, large ? 3 : 4);
  if (large)
    std::fill_n(weights.begin(), 8, 4);
  const TaskConfig prototype(1, 1, large ? 9 : 3, large ? 10 : 4, large ? 100 : 20, weights);
  if (params_only) {
    auto context = build_context(params.m, prototype.r0, params.bits, params.columns);
    std::cout << "scan profile=" << profile << " bits=" << params.bits << " c=" << params.columns
              << " Q_bits=" << context.logOfProduct(context.getCtxtPrimes())/std::log(2.0)
              << " QP_bits=" << context.logOfProduct(context.getCtxtPrimes() |
                                                   context.getSpecialPrimes())/std::log(2.0)
              << " security=" << context.securityLevel()
              << " ctxt_primes=" << context.getCtxtPrimes().card()
              << " special_primes=" << context.getSpecialPrimes().card() << '\n';
    return;
  }
  std::cout << "benchmark profile=" << profile << " seed=" << seed << " repeats=" << repeats << '\n';
  BenchSession session(prototype, params);
  const auto run = [&](long d, long M, long repetition) {
    const TaskConfig task(d, M, prototype.a, prototype.b, prototype.V_min, weights);
    auto labels = random_labels(task, params.slots, seed + repetition);
    for (auto& row : labels) {
      row[0] = 1;
      row[1] = -1;
    }
    session.run(std::string(1, profile) + "_d" + std::to_string(d) + "_M" + std::to_string(M) +
                    "_rep" + std::to_string(repetition + 1),
                task, labels, false, variant, (repetition + d + M) % 2 == 0,
                malicious_bound, phase_aligned, malicious_l2_bound, phase_optimal,
                phase_pre_reduction);
  };
  for (long repetition = 0; repetition < repeats; ++repetition) {
    if (probe) {
      run(80, params.slots / 80, repetition);
    } else {
      for (long d : {14L, 80L}) {
        run(d, 1, repetition);
        run(d, params.slots / d, repetition);
      }
    }
  }
}

void audit_crt(char profile)
{
  const long m = profile == 'A' ? 65535 : 21845;
  const long width = profile == 'A' ? 12 : 8;
  const long t = modulus(width);
  auto context = helib::ContextBuilder<helib::BGV>().m(m).p(2).r(width)
                     .buildModChain(false).build();
  const auto& ea = context.getEA();
  std::vector<long> rows(context.getPhiM(), 0), slots(ea.size(), 0);
  NTL::ZZX polynomial;
  const auto start = Clock::now();
  for (long col = 0; col < ea.size(); ++col) {
    slots[col] = 1;
    ea.encode(polynomial, slots);
    for (long j = 0; j < context.getPhiM(); ++j) {
      long entry = residue(NTL::conv<long>(NTL::coeff(polynomial, j)), t);
      if (entry >= t / 2)
        entry -= t;
      rows[j] += std::abs(entry);
    }
    slots[col] = 0;
  }
  const long maximum = *std::max_element(rows.begin(), rows.end());
  const long quotient_bound = (maximum + t / 2) / t;
  const auto target = std::max_element(rows.begin(), rows.end()) - rows.begin();
  std::vector<long> witness(ea.size());
  for (long col = 0; col < ea.size(); ++col) {
    slots[col] = 1;
    ea.encode(polynomial, slots);
    long entry = residue(NTL::conv<long>(NTL::coeff(polynomial, target)), t);
    if (entry >= t / 2)
      entry -= t;
    witness[col] = entry < 0 ? -1 : 1;
    slots[col] = 0;
  }
  ea.encode(polynomial, witness);
  long centered = residue(NTL::conv<long>(NTL::coeff(polynomial, target)), t);
  if (centered >= t / 2)
    centered -= t;
  require((maximum - centered) / t == quotient_bound &&
              (maximum - centered) % t == 0,
          "CRT quotient bound witness failed");
  std::cout << "crt profile=" << profile << " m=" << m << " t=" << t
            << " n=" << rows.size() << " slots=" << ea.size()
            << " max_row_l1=" << maximum << " quotient_inf_bound=" << quotient_bound
            << " attained_at_row=" << target
            << " dense_surplus_stress_bound=" << 2 * quotient_bound
            << " elapsed_s=" << std::chrono::duration<double>(Clock::now() - start).count() << '\n';
  for (std::size_t row = 0; row < rows.size(); ++row)
    std::cout << "crt_row index=" << row << " l1=" << rows[row] << '\n';
}

void sweep_parameters(char profile)
{
  const bool large = profile == 'A';
  auto context = helib::ContextBuilder<helib::BGV>().m(large ? 65535 : 21845)
                     .p(2).r(large ? 12 : 8).buildModChain(false).build();
  for (long columns : large ? std::vector<long>{3, 4} : std::vector<long>{6, 7}) {
    for (long bits = large ? 490 : 296; bits <= (large ? 520 : 315); ++bits) {
      // HElib exposes this pair specifically for parameter generation.
      context.clearModChain();
      context.buildModChain(bits, columns);
      std::cout << "scan profile=" << profile << " bits=" << bits << " c=" << columns
                << " Q_bits=" << context.logOfProduct(context.getCtxtPrimes())/std::log(2.0)
                << " QP_bits=" << context.logOfProduct(context.getCtxtPrimes() |
                                                     context.getSpecialPrimes())/std::log(2.0)
                << " security=" << context.securityLevel()
                << " ctxt_primes=" << context.getCtxtPrimes().card()
                << " special_primes=" << context.getSpecialPrimes().card() << '\n';
    }
  }
}

long positive_arg(std::string_view key, const std::string& arg)
{
  std::size_t parsed = 0;
  const long value = std::stol(arg, &parsed);
  require(parsed == arg.size() && value > 0, std::string(key) + " requires a positive integer");
  return value;
}

} // namespace

int main(int argc, char** argv)
{
  std::cout << std::fixed << std::setprecision(3) << std::unitbuf;
  try {
    NTL::SetNumThreads(1);
    const std::string_view mode = argc > 1 ? argv[1] : "--check";
    if (mode == "--help") {
      std::cout << "usage: iwmc_bench --oracle | --check | --bench A|B|all | --probe A|B\n"
                   "       options: --bits N --columns N --repeats N --seed N\n"
                   "                --variant baseline|optimized|paired (default optimized)\n"
                   "                --mal-bound N (fresh c0 += t*error, dense signs bounded by N)\n"
                   "                --phase-aligned (cosine signs instead of random signs)\n"
                   "                --mal-l2-bound N --phase-optimal (integer L2 operator direction)\n"
                   "                --phase-pre (apply the L2 bound before reduction modulo Phi_m)\n"
                   "       iwmc_bench --params A|B --bits N --columns N\n"
                   "       iwmc_bench --sweep A|B\n"
                   "       iwmc_bench --crt A|B (exact centered CRT row norms and witness)\n";
      return 0;
    }
    if (mode == "--crt" || mode == "--sweep") {
      require(argc == 3 && (std::string_view(argv[2]) == "A" || std::string_view(argv[2]) == "B"),
              "--crt/--sweep requires A or B");
      if (mode == "--crt")
        audit_crt(argv[2][0]);
      else
        sweep_parameters(argv[2][0]);
      return 0;
    }
    const bool bench = mode == "--bench" || mode == "--probe" || mode == "--params";
    require(bench || mode == "--check" || mode == "--oracle", "unknown mode (see --help)");
    const std::string_view profile = bench && argc > 2 ? argv[2] : "all";
    require(profile == "A" || profile == "B" || (mode != "--probe" && profile == "all"),
            "select benchmark profile A, B or all (probe requires A or B)");
    long bits = 0, columns = bench ? 0 : 2, repeats = 1;
    long malicious_bound = 0, malicious_l2_bound = 0;
    bool phase_aligned = false, phase_optimal = false, phase_pre_reduction = false;
    std::uint64_t seed = 20261120;
    Variant variant = Variant::Optimized;
    for (int i = bench ? 3 : 2; i < argc; i += 2) {
      const std::string_view option = argv[i];
      if (option == "--phase-aligned" || option == "--phase-optimal" ||
          option == "--phase-pre") {
        if (option == "--phase-aligned")
          phase_aligned = true;
        else if (option == "--phase-optimal")
          phase_optimal = true;
        else
          phase_pre_reduction = true;
        --i;
        continue;
      }
      require(i + 1 < argc, "missing option value");
      if (option == "--variant") {
        const std::string_view value = argv[i + 1];
        if (value == "baseline")
          variant = Variant::Baseline;
        else if (value == "optimized")
          variant = Variant::Optimized;
        else if (value == "paired")
          variant = Variant::Paired;
        else
          throw std::runtime_error("invalid variant (see --help)");
        continue;
      }
      const long value = positive_arg(option, argv[i + 1]);
      if (option == "--bits")
        bits = value;
      else if (option == "--columns")
        columns = value;
      else if (option == "--repeats" && bench)
        repeats = value;
      else if (option == "--seed")
        seed = static_cast<std::uint64_t>(value);
      else if (option == "--mal-bound")
        malicious_bound = value;
      else if (option == "--mal-l2-bound")
        malicious_l2_bound = value;
      else
        throw std::runtime_error("unexpected option " + std::string(option));
    }
    if (bench) {
      if (profile != "B")
        run_bench('A', mode == "--probe", bits, columns, repeats, seed, variant, malicious_bound,
                  phase_aligned, malicious_l2_bound, phase_optimal, phase_pre_reduction,
                  mode == "--params");
      if (profile != "A")
        run_bench('B', mode == "--probe", bits, columns, repeats, seed, variant, malicious_bound,
                  phase_aligned, malicious_l2_bound, phase_optimal, phase_pre_reduction,
                  mode == "--params");
    } else {
      run_checks(mode == "--oracle", bits > 0 ? bits : 350, columns, seed, variant,
                 malicious_bound, phase_aligned);
    }
  } catch (const std::exception& error) {
    std::cerr << "ERROR " << error.what() << '\n';
    return 1;
  }
  return 0;
}
