#include <helib/helib.h>
#include <NTL/BasicThreadPool.h>
#include <NTL/lzz_pX.h>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <vector>

// R[:,j] is X^j mod Phi_m, in the ordinary degree<n power basis.
// Stream columns to keep storage O(n), and accumulate exact integer bounds.
int main(int argc, char** argv)
{
  try {
    if (argc != 3) throw std::runtime_error("usage: iwmc_reduction A|B output-directory");
    const bool large = std::string(argv[1]) == "A";
    if (!large && std::string(argv[1]) != "B") throw std::runtime_error("bad profile");
    NTL::SetNumThreads(1);
    const long m = large ? 65535 : 21845;
    auto context = helib::ContextBuilder<helib::BGV>().m(m).p(2).r(1).buildModChain(false).build();
    const long n = context.getPhiM();
    const auto& phi = context.getZMStar().getPhimX();
    std::vector<std::pair<long,long>> terms;
    for (long j = 0; j < n; ++j) {
      const long a = NTL::conv<long>(NTL::coeff(phi, j));
      if (a) terms.emplace_back(j, a);
    }
    std::vector<long> column(n), row_abs(n), row_square(n), row_weighted(n);
    std::vector<long> previous_column(n), row_pair_scaled(n);
    constexpr long pair_scale = 65536;
    std::vector<long> pair_sqrt(8193);
    for (long a = 0; a <= 8192; ++a) {
      const long value = a * pair_scale * pair_scale;
      long root = static_cast<long>(std::sqrt(static_cast<double>(value)));
      while (root * root < value) ++root;
      while (root > 0 && (root-1)*(root-1) >= value) --root;
      pair_sqrt[a] = root;
    }
    std::vector<long> raw(m), projected(n);
    NTL::SetSeed(NTL::to_ZZ(20261121));
    for (auto& x : raw) x = NTL::RandomBnd(7) - 3;
    std::vector<long> col_abs(m), col_square(m);
    std::int64_t frob_squared = 0;
    long max_col_abs = 0, max_element = 0, start = 0;
    column[0] = 1;
    const auto begin = std::chrono::steady_clock::now();
    for (long j = 0; j < m; ++j) {
      long abs_sum = 0, square_sum = 0;
      for (long k = 0; k < n; ++k) {
        const long x = column[(start + k) % n];
        if (std::abs(x) > 64) throw std::runtime_error("pair-norm lookup coefficient range exceeded");
        abs_sum += std::abs(x);
        square_sum += x * x;
        max_element = std::max(max_element, std::abs(x));
      }
      col_abs[j] = abs_sum; col_square[j] = square_sum;
      frob_squared += square_sum;
      max_col_abs = std::max(max_col_abs, abs_sum);
      for (long k = 0; k < n; ++k) {
        const long x = column[(start + k) % n];
        if (j % 2 == 0) {
          previous_column[k] = x;
          if (j == m-1) row_pair_scaled[k] += std::abs(x) * pair_scale;
        } else {
          row_pair_scaled[k] += pair_sqrt[x*x + previous_column[k]*previous_column[k]];
        }
        row_abs[k] += std::abs(x);
        row_square[k] += x * x;
        row_weighted[k] += std::abs(x) * abs_sum;
        projected[k] += x * raw[j];
      }
      // Shift by X using a circular buffer, then reduce the one leading term.
      const long leading = column[(start + n - 1) % n];
      start = (start + n - 1) % n;
      column[start] = 0;
      if (leading)
        for (const auto& [k, a] : terms) column[(start + k) % n] -= leading * a;
    }
    // Independent polynomial division verifies the streaming definition.
    NTL::ZZX raw_poly, remainder;
    for (long j = 0; j < m; ++j) NTL::SetCoeff(raw_poly, j, raw[j]);
    NTL::rem(remainder, raw_poly, phi);
    for (long j = 0; j < n; ++j)
      if (NTL::coeff(remainder, j) != projected[j]) throw std::runtime_error("column recurrence mismatch");
    NTL::ZZ norm1inf = NTL::ZZ(max_col_abs) * *std::max_element(row_abs.begin(), row_abs.end());
    const long weighted_max = *std::max_element(row_weighted.begin(), row_weighted.end());
    const long norm_squared = std::min({NTL::conv<long>(norm1inf), weighted_max, static_cast<long>(frob_squared)});
    std::ofstream rows(std::string(argv[2]) + "/reduction-rows-" + argv[1] + ".csv");
    rows << "row,absolute_sum,square_sum,absolute_gram_row_upper,pair_norm_sum_upper_scaled65536\n";
    for (long j = 0; j < n; ++j) rows << j << ',' << row_abs[j] << ',' << row_square[j] << ',' << row_weighted[j] << ',' << row_pair_scaled[j] << '\n';
    std::ofstream cols(std::string(argv[2]) + "/reduction-columns-" + argv[1] + ".csv");
    cols << "column,absolute_sum,square_sum\n";
    for (long j = 0; j < m; ++j) cols << j << ',' << col_abs[j] << ',' << col_square[j] << '\n';
    // Fast transpose via the generating series of the Phi recurrence.
    // y[0:n]=v, D=reverse(Phi); y=(v*D mod X^n)/D mod X^m.
    // This is exact modulo q and uses polynomial inverse/multiplication.
    NTL::zz_p::init(17075888025763841L); // actual frozen B compute prime
    NTL::zz_pX denominator, initial, numerator, inverse, series;
    for (long j = 0; j <= n; ++j) NTL::SetCoeff(denominator, j, NTL::conv<NTL::zz_p>(NTL::coeff(phi, n-j)));
    for (long j = 0; j < n; ++j) NTL::SetCoeff(initial, j, NTL::random_zz_p());
    const auto transpose_begin = std::chrono::steady_clock::now();
    NTL::MulTrunc(numerator, initial, denominator, n);
    NTL::InvTrunc(inverse, denominator, m);
    NTL::MulTrunc(series, numerator, inverse, m);
    const double transpose_ms = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-transpose_begin).count();
    NTL::zz_p left, right;
    for (long j = 0; j < m; ++j) left += NTL::coeff(series,j) * raw[j];
    for (long j = 0; j < n; ++j) right += NTL::coeff(initial,j) * NTL::conv<NTL::zz_p>(projected[j]);
    if (left != right) throw std::runtime_error("transpose dot identity mismatch");
    std::cout << std::fixed << std::setprecision(6)
              << "profile=" << argv[1] << " m=" << m << " n=" << n
              << " phi_nonzero=" << terms.size() << " Frobenius_squared=" << frob_squared
              << " norm1=" << max_col_abs << " normInf=" << *std::max_element(row_abs.begin(), row_abs.end())
              << " spectral_squared_upper=" << norm_squared << " max_element=" << max_element
              << " transpose_ms=" << transpose_ms << " transpose_dot_PASS=1 column_remainder_PASS=1"
              << " elapsed_s=" << std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count() << '\n';
    return 0;
  } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
