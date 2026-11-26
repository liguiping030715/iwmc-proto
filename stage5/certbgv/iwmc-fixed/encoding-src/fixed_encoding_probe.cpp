#include <helib/helib.h>
#include <fstream>
#include <vector>
#include <random>
using namespace helib;
static bool same(const std::vector<long>& a,const std::vector<long>& b){for(size_t i=0;i<a.size();++i)if(((a[i]-b[i])%193+193)%193)return false;return true;}
int main(int argc,char**argv){
 const char* out=argc>1?argv[1]:"encoding-equivalence.json";
 Context ctx=ContextBuilder<BGV>().m(21845).p(193).r(1).bits(300).c(3).build();
 const auto& ea=ctx.getEA(); const long n=ea.size();
 std::vector<std::vector<long>> cases;
 cases.push_back(std::vector<long>(n,-1)); cases.push_back(std::vector<long>(n,0)); cases.push_back(std::vector<long>(n,1));
 for(long x=0;x<=10;x++)for(long y=0;x+y<=10;y++){std::vector<long> z(n,0);for(long i=0;i<x;i++)z[i]=1;for(long i=x;i<x+y;i++)z[i]=-1;cases.push_back(z);}
 std::mt19937_64 gen(0x5a17);std::vector<long> r(n);for(auto&x:r)x=long(gen()%3)-1;cases.push_back(r);
 long pass=0; long maxstd=0; for(const auto&v:cases){NTL::ZZX p;ea.encode(p,v);std::vector<long>d;ea.decode(d,p);if(same(v,d))++pass;for(long i=0;i<p.rep.length();++i){long a=NTL::conv<long>(NTL::coeff(p,i));if(a<0)a=-a;if(a>maxstd)maxstd=a;}}
 std::ofstream f(out);f<<"{\n  \"status\": \""<<(pass==(long)cases.size()?"PASS":"FAIL")<<"\",\n  \"m\":21845,\n  \"p\":193,\n  \"slots\":"<<n<<",\n  \"cases\":"<<cases.size()<<",\n  \"round_trip_pass\":"<<pass<<",\n  \"max_standard_power_coefficient_observed\":"<<maxstd<<",\n  \"scope\":\"implementation check only; not a universal powerful-basis coefficient proof\"\n}\n";return pass==(long)cases.size()?0:2;
}
