#include <helib/helib.h>
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
using namespace helib;
constexpr long P=193, K=10;
static long mp(long x){x%=P;return x<0?x+P:x;}
static bool equal(const std::vector<long>& a,const std::vector<long>& b){for(size_t i=0;i<a.size();++i)if(mp(a[i])!=mp(b[i]))return false;return true;}
static std::vector<long> dec(const Context& c,const SecKey& s,const Ctxt& x){NTL::ZZX p;s.Decrypt(p,x);std::vector<long> v;c.getEA().decode(v,p);return v;}
struct Result{bool ok=false,raw_three=false;long tensor=0,relin=0;double ms=0;};
static Result run(const Context& c,const SecKey& s,const PubKey& pk,const std::vector<std::vector<long>>& z,bool eager){
 std::vector<Ctxt> in;for(auto&v:z){in.emplace_back(pk);c.getEA().encrypt(in.back(),pk,v);} const auto fixed=c.getCtxtPrimes();
 Ctxt V(pk),L(pk);std::vector<long>wantV(c.getEA().size()),wantL(c.getEA().size());auto t=std::chrono::steady_clock::now();
 for(long i=0;i<K;i++){Ctxt q=in[i];q.multiplyByFixed(in[i],fixed);if(eager){q.reLinearize();}V+=q;L+=in[i];for(long j=0;j<c.getEA().size();j++){wantV[j]+=z[i][j]*z[i][j];wantL[j]+=z[i][j];}}
 Result r;r.tensor=K;r.raw_three=!V.inCanonicalForm();if(!eager){V.reLinearize();r.relin=1;}else r.relin=K;r.ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();r.ok=equal(dec(c,s,V),wantV)&&equal(dec(c,s,L),wantL);return r;
}
int main(int argc,char**argv){
 const char*out=argc>1?argv[1]:"aggregation-correctness.json";Context c=ContextBuilder<BGV>().m(21845).p(P).r(1).bits(300).c(3).build();SecKey s(c);s.GenSecKey(P,1);s.GenKeySWmatrix(2,1,0,0,P);const PubKey&pk=s;long n=c.getEA().size();bool all=true,raw=true;Result lastE,lastL;
 for(long x=0;x<=10;x++)for(long y=0;x+y<=10;y++){std::vector<std::vector<long>> z(K,std::vector<long>(n));for(long i=0;i<x;i++)z[i][0]=1;for(long i=x;i<x+y;i++)z[i][0]=-1;auto e=run(c,s,pk,z,true),l=run(c,s,pk,z,false);all&=e.ok&&l.ok;raw&=l.raw_three;lastE=e;lastL=l;}
 std::mt19937_64 g(7);std::vector<std::vector<long>> z(K,std::vector<long>(n));for(auto&v:z)for(auto&x:v)x=long(g()%3)-1;auto e=run(c,s,pk,z,true),l=run(c,s,pk,z,false);all&=e.ok&&l.ok;raw&=l.raw_three;
 bool mismatch=false,empty=false;try{Ctxt a(pk),b(pk);std::vector<long>v(n,1);c.getEA().encrypt(a,pk,v);c.getEA().encrypt(b,pk,v);b.bringToSet(IndexSet(c.getCtxtPrimes().first()));a.multiplyByFixed(b,c.getCtxtPrimes());}catch(...){mismatch=true;}try{Ctxt a(pk),b(pk);a.multiplyByFixed(b,c.getCtxtPrimes());}catch(...){empty=true;}
 std::ofstream f(out);f<<"{\n\"status\":\""<<(all&&raw&&mismatch&&empty?"PASS":"FAIL")<<"\",\n\"states66\":66,\n\"random_batch\":true,\n\"eager\":{\"tensor\":10,\"effective_relinearizations\":10,\"ms\":"<<e.ms<<"},\n\"lazy\":{\"tensor\":10,\"effective_relinearizations\":1,\"raw_three_component_seen\":"<<(raw?"true":"false")<<",\"ms\":"<<l.ms<<"},\n\"rejections\":{\"primeSet_mismatch\":"<<(mismatch?"true":"false")<<",\"empty_ciphertext\":"<<(empty?"true":"false")<<"}\n}\n";return all&&raw&&mismatch&&empty?0:2;}
