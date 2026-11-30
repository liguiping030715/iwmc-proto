#include <helib/helib.h>
#include <chrono>
#include <fstream>
#include <map>
#include <vector>
#include <iostream>
#define main frozen_stock_main
#include "../../tiered-jointpoly-02/source/tiered_stock.cpp"
#undef main
using Clock=std::chrono::steady_clock; using namespace helib;
static bool same2(const std::vector<long>&a,const std::vector<long>&b){for(size_t i=0;i<a.size();i++){long x=a[i]%193,y=b[i]%193;if(x<0)x+=193;if(y<0)y+=193;if(x!=y)return false;}return true;}
int main(int argc,char**argv){const char*out=argc>1?argv[1]:"stock-eager-raw.csv";Context c=ContextBuilder<BGV>().m(21845).p(193).r(1).bits(300).c(3).build();SecKey sk(c);sk.GenSecKey(193,1);sk.GenKeySWmatrix(2,1,0,0,193);const PubKey&pk=sk;long n=c.getEA().size();std::vector<std::vector<long>>p(10,std::vector<long>(n));std::vector<long>w(n);for(long j=0;j<n;j++){long ax=0,ay=0,bx=0,by=0;for(long i=0;i<10;i++){long z=((17*j+5*i+1)%3)-1;p[i][j]=z;if(i<3){if(z>0)ax++;if(z<0)ay++;}else{if(z>0)bx++;if(z<0)by++;}}w[j]=(5*(ax+ay)+bx+by>=11&&5*ax+bx>=3*(5*ay+by));}std::vector<Ctxt>ct;for(auto&v:p){ct.emplace_back(pk);c.getEA().encrypt(ct.back(),pk,v);}std::ofstream f(out);f<<"route,trial,aggregation_ms,decision_ms,total_ms,ok\n";for(int t=-1;t<10;t++){auto s=Clock::now();Ctxt ax(pk),ay(pk),bx(pk),by(pk);for(long i=0;i<10;i++){Ctxt q=ct[i];q.multiplyBy(ct[i]);Ctxt pos=q;pos+=ct[i];pos.multByConstant(97L);Ctxt neg=q;neg-=ct[i];neg.multByConstant(97L);if(i<3){ax+=pos;ay+=neg;}else{bx+=pos;by+=neg;}}auto m=Clock::now();std::map<std::string,Ctxt>in;in.emplace("ax",ax);in.emplace("ay",ay);in.emplace("bx",bx);in.emplace("by",by);Ctxt r=run(pk,in);auto z=Clock::now();NTL::ZZX poly;sk.Decrypt(poly,r);std::vector<long>got;c.getEA().decode(got,poly);if(!same2(got,w)){std::cerr<<"FAIL correctness\n";return 2;}if(t>=0)f<<"stock-eager,"<<t<<','<<std::chrono::duration<double,std::milli>(m-s).count()<<','<<std::chrono::duration<double,std::milli>(z-m).count()<<','<<std::chrono::duration<double,std::milli>(z-s).count()<<",1\n";}}
