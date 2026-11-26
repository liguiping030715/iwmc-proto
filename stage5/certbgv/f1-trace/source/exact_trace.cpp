#include <helib/helib.h>
#include <helib/sample.h>
#include <NTL/ZZX.h>
#include <chrono>
#include <iostream>
#include <numeric>
#include <random>

using namespace NTL;
namespace {
long phi(long n){long r=n; for(long p=2;p*p<=n;++p)if(n%p==0){while(n%p==0)n/=p;r=r/p*(p-1);}if(n>1)r=r/n*(n-1);return r;}
long mobius(long n){long s=1;for(long p=2;p*p<=n;++p)if(n%p==0){n/=p;s=-s;if(n%p==0)return 0;while(n%p==0)n/=p;}if(n>1)s=-s;return s;}
long ramanujan(long m,long k){long d=std::gcd(m,k%m);long q=m/d;return mobius(q)*(phi(m)/phi(q));}
ZZ trace_ramanujan(const ZZX& a,long m){ZZ t(0);for(long i=0;i<a.rep.length();++i) if(!IsZero(coeff(a,i))) t+=coeff(a,i)*ramanujan(m,i);return t;}
long maxbits(const ZZX& f){long b=0;for(long i=0;i<f.rep.length();++i)b=std::max(b,NumBits(abs(coeff(f,i))));return b;}
ZZX from_small(const helib::zzX& a){ZZX f;for(long i=0;i<a.length();++i)SetCoeff(f,i,a[i]);return f;}
ZZ powmodring(ZZX base,long e,const ZZX& phim,long m){ZZX out;SetCoeff(out,0,1);while(e){if(e&1)MulMod(out,out,base,phim);e>>=1;if(e)MulMod(base,base,base,phim);}return trace_ramanujan(out,m);}
void run(const char* tag,const ZZX& f,const ZZX& phim,long m){
 ZZX fb;for(long i=0;i<f.rep.length();++i)if(!IsZero(coeff(f,i)))SetCoeff(fb,(m-(i%m))%m,coeff(f,i));rem(fb,fb,phim);
 ZZX h;MulMod(h,f,fb,phim);for(long k: {1,2,4,8,16}){auto s=std::chrono::steady_clock::now();ZZ v=powmodring(h,k,phim,m);auto e=std::chrono::steady_clock::now();std::cout<<"case="<<tag<<" m="<<m<<" k="<<k<<" trace="<<v<<" trace_bits="<<NumBits(v)<<" coeff_bits="<<maxbits(h)<<" ms="<<std::chrono::duration_cast<std::chrono::milliseconds>(e-s).count()<<"\n";}
}
}
int main(){
 helib::Context unit=helib::ContextBuilder<helib::BGV>().m(15).p(2).r(1).bits(30).c(2).build(); ZZX uone;SetCoeff(uone,0,1);run("unit_m15_constant",uone,unit.getZMStar().getPhimX(),15);ZZX umono;SetCoeff(umono,3,1);run("unit_m15_monomial",umono,unit.getZMStar().getPhimX(),15);
 const long m=21845; helib::Context c=helib::ContextBuilder<helib::BGV>().m(m).p(193).r(1).bits(300).c(3).build(); const ZZX& phim=c.getZMStar().getPhimX();
 ZZX one;SetCoeff(one,0,1);run("constant",one,phim,m); ZZX mono;SetCoeff(mono,37,1);run("monomial",mono,phim,m);
 std::mt19937_64 rng(20261126);ZZX rnd;for(long i=0;i<c.getPhiM();++i)SetCoeff(rnd,i,long(rng()%3)-1);run("random_ternary",rnd,phim,m);
 helib::zzX sm;helib::sampleSmallBounded(sm,c);ZZX sf=from_small(sm);run("small_bounded_candidate",sf,phim,m);
 helib::zzX ge;double sigma=3.2*std::sqrt(double(m));helib::sampleGaussianBounded(ge,c,sigma);ZZX gf=from_small(ge);run("gaussian_bounded_candidate",gf,phim,m);
}
