// Full fixed lazy execution.  Each tier merges its unrelinearized squares;
// run_fixed_lazy independently merges the four final cross-tier products.
#define main fixed_lazy_direct_main
#include "fixed-lazy.cpp"
#undef main

static std::pair<Ctxt, Ctxt> fixed_totals_lazy(const PubKey& pk,
                                                const std::vector<Ctxt>& input,
                                                long begin,
                                                long end)
{
  const IndexSet top = pk.getContext().getCtxtPrimes();
  Ctxt l = normalize(input.at(begin), top);
  Ctxt v = l;
  v.squareFixed(top);              // exactly three components, no relin yet
  v.factorAlignFixed(1);
  for (long i = begin + 1; i < end; ++i) {
    Ctxt zi = normalize(input.at(i), top);
    Ctxt sq = zi;
    sq.squareFixed(top);            // exactly three components, no relin yet
    sq.factorAlignFixed(1);
    v.addFixed(sq, 1);              // compatible s^2 handle is preserved
    l.addFixed(zi, 1);
  }
  v.reLinearizeFixed(top);          // one relinearization per tier
  v.factorAlignFixed(1);
  return {v, l};
}

static std::pair<Ctxt, Ctxt> counts_from_totals_lazy(const PubKey& pk,
                                                      Ctxt v,
                                                      Ctxt l)
{
  const IndexSet top = pk.getContext().getCtxtPrimes();
  v = normalize(v, top); l = normalize(l, top);
  Ctxt x = v; x.addFixed(l, 1); x.scalarMulFixed(97);
  Ctxt y = v; y.subFixed(l, 1); y.scalarMulFixed(97);
  return {x, y};
}

static long digit_lazy(long n, long i)
{
  long d = 1; for (long j = 0; j < i; ++j) d *= 3;
  return ((n / d) % 3) - 1;
}

int main()
{
  Context c = ContextBuilder<BGV>().m(21845).p(193).r(1).bits(300).c(3).build();
  SecKey s(c); s.GenSecKey(193, 1); s.GenKeySWmatrix(2, 1, 0, 0, 193);
  const PubKey& pk = s; const long slots = c.getEA().size(); constexpr long total = 59049;
  long tested = 0;
  try {
    for (long base = 0; base < total; base += slots) {
      std::vector<std::vector<long>> plain(10, std::vector<long>(slots));
      std::vector<long> want(slots);
      for (long j = 0; j < slots && base + j < total; ++j) {
        long ax = 0, ay = 0, bx = 0, by = 0;
        for (long i = 0; i < 10; ++i) {
          const long z = digit_lazy(base + j, i); plain[i][j] = z;
          if (i < 3) { if (z > 0) ++ax; if (z < 0) ++ay; }
          else       { if (z > 0) ++bx; if (z < 0) ++by; }
        }
        want[j] = (5 * (ax + ay) + bx + by >= 11 && 5 * ax + bx >= 3 * (5 * ay + by));
      }
      std::vector<Ctxt> input;
      for (const auto& pt : plain) { input.emplace_back(pk); c.getEA().encrypt(input.back(), pk, pt); }
      auto a_t = fixed_totals_lazy(pk, input, 0, 3);
      auto b_t = fixed_totals_lazy(pk, input, 3, 10);
      auto a = counts_from_totals_lazy(pk, a_t.first, a_t.second);
      auto b = counts_from_totals_lazy(pk, b_t.first, b_t.second);
      std::map<std::string, Ctxt> in;
      in.emplace("ax", a.first); in.emplace("ay", a.second);
      in.emplace("bx", b.first); in.emplace("by", b.second);
      Ctxt out = run_fixed_lazy(pk, in);
      if (!eq(dec(c, s, out), want)) throw std::runtime_error("decryption mismatch");
      tested += std::min(slots, total - base);
    }
  } catch (const std::exception& e) {
    std::cerr << "EXCEPTION after=" << tested << " " << e.what() << "\n";
    return 3;
  }
  std::cout << "PASS full-fixed-lazy raw_inputs=" << tested << "\n";
  return 0;
}
