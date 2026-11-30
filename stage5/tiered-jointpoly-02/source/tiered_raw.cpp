#define main tiered_stock_hidden_main
#include "tiered_stock.cpp"
#undef main

// Enumerate raw ternary client inputs, homomorphically derive tier counts, then
// evaluate the frozen D5-39 DAG.  No plaintext pre-aggregation is used here.
static long ternary_digit(long n, long i) { return ((n / NTL::power_long(3, i)) % 3) - 1; }
int main()
{
  Context c = ContextBuilder<BGV>().m(21845).p(193).r(1).bits(300).c(3).build();
  SecKey s(c); s.GenSecKey(193, 1); s.GenKeySWmatrix(2, 1, 0, 0, 193);
  const PubKey& pk=s; const long slots=c.getEA().size(); const long total=59049;
  bool ok=true; long tested=0;
  for (long base=0;base<total;base+=slots) {
    std::vector<std::vector<long>> plain(10, std::vector<long>(slots));
    std::vector<long> want(slots);
    for (long j=0;j<slots && base+j<total;j++) {
      long ax=0, ay=0, bx=0, by=0;
      for(long i=0;i<10;i++) { long z=ternary_digit(base+j,i); plain[i][j]=z; if(i<3) { if(z>0)ax++; if(z<0)ay++; } else { if(z>0)bx++; if(z<0)by++; } }
      want[j]=(5*(ax+ay)+bx+by>=11 && 5*ax+bx>=3*(5*ay+by));
    }
    Ctxt ax(pk), ay(pk), bx(pk), by(pk);
    for(long i=0;i<10;i++) {
      Ctxt z(pk); c.getEA().encrypt(z,pk,plain[i]); Ctxt sq=z; sq.multiplyBy(z);
      Ctxt pos=sq; pos+=z; pos.multByConstant(97L);
      Ctxt neg=sq; neg-=z; neg.multByConstant(97L);
      if(i<3) { ax+=pos; ay+=neg; } else { bx+=pos; by+=neg; }
    }
    std::map<std::string,Ctxt> in;
    in.emplace("ax",ax); in.emplace("ay",ay); in.emplace("bx",bx); in.emplace("by",by);
    Ctxt out=run(pk,in); if(!eq(dec(c,s,out),want)) { ok=false; break; } tested+=std::min(slots,total-base);
  }
  std::ofstream f("raw-correctness.json");
  f << "{\n  \"status\": \"" << (ok?"PASS":"FAIL") << "\",\n  \"raw_inputs\": " << tested << "\n}\n";
  std::cout << (ok?"PASS":"FAIL") << " raw_inputs=" << tested << "\n";
  return ok?0:2;
}
