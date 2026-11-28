#include <helib/helib.h>
#include "comparator.h"
#include <vector>
#include <fstream>
#include <iostream>
using namespace helib;
using namespace he_cmp;
static long mp(long a){a%=193;return a<0?a+193:a;}
static std::vector<long> dec(const Context& c,const SecKey& s,const Ctxt& x){
  NTL::ZZX z;s.Decrypt(z,x);std::vector<long> r;c.getEA().decode(r,z);return r;
}
int main(int argc,char** argv){
  const char* out=argc>1?argv[1]:"iz21-u-adapt.json";
  Context c=ContextBuilder<BGV>().m(21845).p(193).r(1).bits(300).c(3).scale(6).build();
  SecKey sk(c);sk.GenSecKey();const PubKey& pk=sk;const EncryptedArray& ea=c.getEA();
  const long n=ea.size();std::vector<std::vector<long>> z(10,std::vector<long>(n));
  std::vector<long> expect(n),five(n,5),zero(n);
  long slot=0;
  for(long x=0;x<=10;++x)for(long y=0;x+y<=10;++y){
    for(long i=0;i<x;++i)z[i][slot]=1;
    for(long i=x;i<x+y;++i)z[i][slot]=-1;
    expect[slot]=(x+y>=5 && x>=3*y);++slot;
  }
  for(long i=slot;i<n;++i)z[i%10][i]=(i&1)?1:-1;
  std::vector<Ctxt> ct;for(auto& v:z){ct.emplace_back(pk);ea.encrypt(ct.back(),pk,v);}
  Ctxt V(pk),L(pk);bool first=true;
  for(long i=0;i<10;++i){Ctxt sq=ct[i];sq.multiplyBy(sq);if(first){V=sq;L=ct[i];first=false;}else{V+=sq;L+=ct[i];}}
  Ctxt c5(pk),c0(pk);ea.encrypt(c5,pk,five);ea.encrypt(c0,pk,zero);
  Comparator cmp(c,UNI,1,1,sk,false);
  Ctxt q1(pk),q2(pk);
  cmp.compare(q1,V,c5);q1.negate();q1.addConstant(NTL::ZZ(1));
  Ctxt T=L;T.multByConstant(2L);T-=V;
  cmp.compare(q2,T,c0);q2.negate();q2.addConstant(NTL::ZZ(1));
  q1.multiplyBy(q2);
  std::vector<long> got=dec(c,sk,q1);bool ok=true;
  for(long i=0;i<66;++i)if(mp(got[i])!=expect[i])ok=false;
  std::ofstream f(out);f<<"{\"status\":\""<<(ok?"PASS":"FAIL")<<"\",\"states\":66,\"slots\":"<<n<<",\"intermediate_decryption\":false}\n";
  std::cout<<(ok?"PASS":"FAIL")<<" slots="<<n<<"\n";return ok?0:2;
}
