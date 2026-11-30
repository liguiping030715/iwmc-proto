#include <helib/helib.h>
#include <chrono>
#include <fstream>
#include <map>
#include <vector>
#include <iostream>

#if defined(TIERED_LAZY)
# define main frozen_tiered_lazy_main
# include "../../tiered-jointpoly-03/source/fixed-lazy.cpp"
# undef main
static constexpr const char* ROUTE="fixed-lazy";
#else
# define main frozen_tiered_eager_main
# include "../../tiered-jointpoly-03/source/fixed-eager.cpp"
# undef main
static constexpr const char* ROUTE="fixed-eager";
#endif

using Clock=std::chrono::steady_clock;
using namespace helib;

static std::pair<Ctxt,Ctxt> totals(const PubKey& pk,const std::vector<Ctxt>& in,long b,long e)
{
  const IndexSet top=pk.getContext().getCtxtPrimes();
  Ctxt l=normalize(in.at(b),top), v=l;
#if defined(TIERED_LAZY)
  v.squareFixed(top); v.factorAlignFixed(1);
#else
  v.squareFixed(top); v.reLinearizeFixed(top); v.factorAlignFixed(1);
#endif
  for(long i=b+1;i<e;i++) {
    Ctxt z=normalize(in.at(i),top), q=z;
    q.squareFixed(top);
#if !defined(TIERED_LAZY)
    q.reLinearizeFixed(top);
#endif
    q.factorAlignFixed(1); v.addFixed(q,1); l.addFixed(z,1);
  }
#if defined(TIERED_LAZY)
  v.reLinearizeFixed(top); v.factorAlignFixed(1);
#endif
  return {v,l};
}
static std::pair<Ctxt,Ctxt> counts(const PubKey& pk,Ctxt v,Ctxt l)
{
  const IndexSet top=pk.getContext().getCtxtPrimes(); v=normalize(v,top);l=normalize(l,top);
  Ctxt x=v; x.addFixed(l,1); x.scalarMulFixed(97);
  Ctxt y=v; y.subFixed(l,1); y.scalarMulFixed(97); return {x,y};
}
static bool same(const std::vector<long>&a,const std::vector<long>&b)
{for(size_t i=0;i<a.size();i++){long x=a[i]%193,y=b[i]%193;if(x<0)x+=193;if(y<0)y+=193;if(x!=y)return false;}return true;}
int main(int argc,char**argv)
{
  const char* out=argc>1?argv[1]:"raw-performance.csv";
  Context c=ContextBuilder<BGV>().m(21845).p(193).r(1).bits(300).c(3).build();
  SecKey sk(c);sk.GenSecKey(193,1);sk.GenKeySWmatrix(2,1,0,0,193);const PubKey&pk=sk;
  const long n=c.getEA().size();std::vector<std::vector<long>> p(10,std::vector<long>(n));std::vector<long>want(n);
  for(long j=0;j<n;j++){long ax=0,ay=0,bx=0,by=0;for(long i=0;i<10;i++){long z=((17*j+5*i+1)%3)-1;p[i][j]=z;if(i<3){if(z>0)ax++;if(z<0)ay++;}else{if(z>0)bx++;if(z<0)by++;}}want[j]=(5*(ax+ay)+bx+by>=11&&5*ax+bx>=3*(5*ay+by));}
  std::vector<Ctxt> in;for(auto& v:p){in.emplace_back(pk);c.getEA().encrypt(in.back(),pk,v);} 
  std::ofstream f(out);f<<"route,trial,aggregation_ms,decision_ms,total_ms,ok\n";
  for(int t=-1;t<10;t++){
    auto s=Clock::now();auto a=totals(pk,in,0,3);auto b=totals(pk,in,3,10);auto m=Clock::now();
    auto ca=counts(pk,a.first,a.second),cb=counts(pk,b.first,b.second);std::map<std::string,Ctxt> q;
    q.emplace("ax",ca.first);q.emplace("ay",ca.second);q.emplace("bx",cb.first);q.emplace("by",cb.second);
#if defined(TIERED_LAZY)
    Ctxt r=run_fixed_lazy(pk,q);
#else
    Ctxt r=run_fixed(pk,q);
#endif
    auto z=Clock::now();
    NTL::ZZX poly;sk.Decrypt(poly,r);std::vector<long> got;c.getEA().decode(got,poly);bool ok=same(got,want);
    if(!ok){std::cerr<<"FAIL correctness\n";return 2;}if(t>=0)f<<ROUTE<<','<<t<<','<<std::chrono::duration<double,std::milli>(m-s).count()<<','<<std::chrono::duration<double,std::milli>(z-m).count()<<','<<std::chrono::duration<double,std::milli>(z-s).count()<<",1\n";
  }
}
