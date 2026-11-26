#pragma once

#include "iwmc_oracle.hpp"

#include <helib/helib.h>

namespace iwmc {

inline helib::Context build_context(long m, long width, long bits, long columns)
{
  return helib::ContextBuilder<helib::BGV>()
      .m(m).p(2).r(width).bits(bits).c(columns).build();
}

inline std::vector<long> encode_labels(const std::vector<std::int8_t>& labels, long mod)
{
  std::vector<long> encoded;
  encoded.reserve(labels.size());
  for (auto z : labels)
    encoded.push_back(z == -1 ? mod - 1 : z);
  return encoded;
}

struct WeightedTotals
{
  helib::Ctxt V, L;
};

// Observer sees the square and running totals for every institution, without
// giving the evaluator a secret key or coupling it to benchmark output.
template<class Observe>
WeightedTotals weighted_totals(const TaskConfig& task,
                               const std::vector<helib::Ctxt>& inputs,
                               Observe&& observe,
                               bool lazy = true)
{
  require(inputs.size() == static_cast<std::size_t>(task.K), "incorrect ciphertext count");
  const auto& key = inputs.front().getPubKey();
  WeightedTotals result{helib::Ctxt(key), helib::Ctxt(key)};
  for (long i = 0; i < task.K; ++i) {
    helib::Ctxt squared = inputs[i];
    if (lazy)
      squared.multLowLvl(squared); // Self-aliasing selects HElib's squaring path.
    else
      squared.square();
    observe("square", squared);
    squared.multByConstant(NTL::ZZ(task.w[i]));
    result.V += squared;
    auto linear = inputs[i];
    linear.multByConstant(NTL::ZZ(task.w[i]));
    result.L += linear;
    observe("V_prefix", result.V);
    observe("L_prefix", result.L);
  }
  if (lazy) {
    observe("V_before_relinearize", result.V);
    result.V.reLinearize();
  }
  return result;
}

inline helib::Ctxt proportional_numerator(const TaskConfig& task, const WeightedTotals& totals)
{
  const long scale = task.b % 2 == 0 ? 1 : 2;
  // b*scale/2 without doubling b.
  const long factor = scale == 1 ? task.b / 2 : task.b;
  auto score = totals.V;
  score.multByConstant(NTL::ZZ(factor - scale * task.a));
  auto linear = totals.L;
  linear.multByConstant(NTL::ZZ(factor));
  score += linear;
  return score;
}

inline void finish_proportion(const TaskConfig& task, helib::Ctxt& score)
{
  if (task.b % 2 != 0)
    score.divideByP();
  require(score.getPtxtSpace() == modulus(task.r), "unexpected score plaintext modulus");
}

inline void align_thresholds(const TaskConfig& task, helib::Ctxt& score, helib::Ctxt& coverage)
{
  coverage.reducePtxtSpace(modulus(task.r_V));
  score.addConstant(NTL::ZZ(modulus(task.r - 1)));
  coverage.addConstant(NTL::ZZ(modulus(task.r_V - 1) - task.V_min));
}

inline long msb_square_count(long width, bool optimized)
{
  return width * (width - 1) / 2 - (optimized ? std::max(0L, width - 3) : 0);
}

inline helib::Ctxt extractMSB_mod2r(const helib::Ctxt& value, long width)
{
  require(width >= 1 && value.getContext().getP() == 2 && value.getPtxtSpace() == modulus(width),
          "binary extraction input has incorrect plaintext modulus");
  std::vector<helib::Ctxt> columns;
  columns.reserve(width - 1);
  long squares = 0;
  auto row = value;
  for (long i = 0; i < width; ++i) {
    row = value;
    for (long j = 0; j < i; ++j) {
      const long precision = width - j;
      // After t squarings the parity is correct modulo 2^min(2^t,t+2).
      // For a column with >=4 bits, the final row can reuse t=k-2.
      if (i - j <= (precision >= 4 ? precision - 2 : precision - 1)) {
        columns[j].square();
        ++squares;
      }
      row -= columns[j];
      row.divideByP();
    }
    if (i + 1 < width)
      columns.push_back(row);
  }
  require(row.getPtxtSpace() == 2 && squares == msb_square_count(width, true),
          "unexpected binary extraction precision or square count");
  return row;
}

inline helib::Ctxt extract_msb(const helib::Ctxt& value, long width, bool optimized = true)
{
  require(value.getPtxtSpace() == modulus(width), "MSB input has incorrect plaintext modulus");
  if (optimized)
    return extractMSB_mod2r(value, width);
  std::vector<helib::Ctxt> digits;
  helib::extractDigits(digits, value, width);
  require(digits.size() == static_cast<std::size_t>(width) &&
              digits.back().getPtxtSpace() == 2,
          "MSB extraction did not return a bit");
  return std::move(digits.back());
}

inline helib::Ctxt bit_and(helib::Ctxt ratio, const helib::Ctxt& coverage)
{
  require(ratio.getPtxtSpace() == 2 && coverage.getPtxtSpace() == 2, "AND expects bits");
  ratio.multiplyBy(coverage);
  return ratio;
}

} // namespace iwmc
