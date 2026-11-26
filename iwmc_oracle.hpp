#pragma once

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace iwmc {

inline void require(bool condition, std::string_view message)
{
  if (!condition)
    throw std::runtime_error(std::string(message));
}

inline long signed_width(long magnitude)
{
  // ceil(log2(magnitude)) + 1, including exact powers of two.
  long width = 1;
  for (long value = magnitude - 1; value > 0; value >>= 1)
    ++width;
  return width;
}

inline long modulus(long width)
{
  require(width >= 0 && width < std::numeric_limits<long>::digits,
          "plaintext modulus exceeds positive long range");
  return 1L << width;
}

inline long residue(long value, long mod)
{
  const long reduced = value % mod;
  return reduced < 0 ? reduced + mod : reduced;
}

struct TaskConfig
{
  long K, d, M, a, b, V_min;
  std::vector<long> w;
  long W = 0;
  long r, r_V, r0;

  TaskConfig(long classes, long images, long numerator, long denominator,
             long coverage, std::vector<long> weights) :
      K(static_cast<long>(weights.size())), d(classes), M(images),
      a(numerator), b(denominator), V_min(coverage), w(std::move(weights))
  {
    const long max = std::numeric_limits<long>::max();
    require(K > 0 && M > 0 && d > 0 && M <= max / d, "invalid task size");
    require(a > 0 && a < b, "ratio must lie in (0, 1)");
    for (long weight : w) {
      require(weight > 0 && weight <= max - W, "invalid institution weight");
      W += weight;
    }
    require(V_min >= 1 && V_min <= W, "coverage must lie in [1, W]");
    require(W <= (max - 1) / b, "weighted score exceeds long range");
    r = signed_width(std::max(a * W, (b - a) * W + 1));
    r_V = signed_width(std::max(V_min, W - V_min + 1));
    r0 = r + b % 2;
    modulus(r0);
  }

  long active_slots() const { return M * d; }
};

using Labels = std::vector<std::vector<std::int8_t>>;

struct Plaintext
{
  long V = 0, H = 0, S = 0, I = 0;
};

inline std::vector<Plaintext> eval_plaintext(const TaskConfig& task,
                                             const Labels& labels,
                                             long nslots)
{
  require(nslots >= task.active_slots(), "task exceeds slot capacity");
  require(labels.size() == static_cast<std::size_t>(task.K), "incorrect institution count");
  for (const auto& row : labels)
    require(row.size() == static_cast<std::size_t>(nslots), "incorrect slot count");

  std::vector<Plaintext> outputs(nslots);
  for (long slot = 0; slot < nslots; ++slot) {
    auto& output = outputs[slot];
    for (long i = 0; i < task.K; ++i) {
      const auto z = labels[i][slot];
      require(z >= -1 && z <= 1, "non-ternary input");
      require(slot < task.active_slots() || z == 0, "nonzero padding");
      if (z != 0)
        output.V += task.w[i];
      if (z == 1)
        output.H += task.w[i];
    }
    output.S = task.b * output.H - task.a * output.V;
    output.I = output.V >= task.V_min && output.S >= 0;
  }
  return outputs;
}

inline Labels random_labels(const TaskConfig& task, long nslots, std::uint64_t seed)
{
  require(nslots >= task.active_slots(), "task exceeds slot capacity");
  std::mt19937_64 rng(seed);
  std::uniform_int_distribution<int> ternary(-1, 1);
  Labels labels(task.K, std::vector<std::int8_t>(nslots));
  for (auto& row : labels) {
    for (long slot = 0; slot < task.active_slots(); ++slot)
      row[slot] = ternary(rng);
  }
  return labels;
}

inline Labels fixture(long nslots, std::initializer_list<std::initializer_list<int>> rows)
{
  Labels labels;
  for (const auto& row : rows) {
    require(row.size() <= static_cast<std::size_t>(nslots), "fixture exceeds slot capacity");
    labels.emplace_back(row.begin(), row.end());
    labels.back().resize(nslots, 0);
  }
  return labels;
}

inline Labels hospital_labels(long nslots)
{
  return fixture(nslots, {{1, 1, 0, -1}, {1, 1, 0, 1}, {-1, 0, 1, 1},
                          {1, 0, 1, 1}, {0, 1, 0, 0}});
}

} // namespace iwmc
