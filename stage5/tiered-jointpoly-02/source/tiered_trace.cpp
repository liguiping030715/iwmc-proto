#include <helib/helib.h>
#include <map>
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace helib;
static long mp(long x){x%=193;return x<0?x+193:x;}
static std::vector<long> dec(const Context&c,const SecKey&s,const Ctxt&x){NTL::ZZX z;s.Decrypt(z,x);std::vector<long>v;c.getEA().decode(v,z);return v;}
static bool eq(const std::vector<long>&a,const std::vector<long>&b){for(size_t i=0;i<a.size();++i)if(mp(a[i])!=mp(b[i]))return false;return true;}

static std::vector<std::string> trace_rows;
static void trace_node(const std::string& id, const Ctxt& c){ std::ostringstream os; os<<id<<","<<c.getPrimeSet()<<","<<c.getIntFactorFixed()<<","<<c.bitCapacity(); trace_rows.push_back(os.str()); }
static Ctxt run(const PubKey&pk,const std::map<std::string,Ctxt>&in){std::map<std::string,Ctxt>v=in;
{ Ctxt t(pk); t.addConstant(NTL::ZZX(1)); v.insert_or_assign("one", t); trace_node("one",t); }
{ Ctxt t=v.at("ax"); t.multiplyBy(v.at("ax")); v.insert_or_assign("a20", t); trace_node("a20",t); }
{ Ctxt t=v.at("ax"); t.multiplyBy(v.at("ay")); v.insert_or_assign("a11", t); trace_node("a11",t); }
{ Ctxt t=v.at("a20"); t.multiplyBy(v.at("ax")); v.insert_or_assign("a30", t); trace_node("a30",t); }
{ Ctxt t=v.at("a11"); t.multiplyBy(v.at("ax")); v.insert_or_assign("a21", t); trace_node("a21",t); }
{ Ctxt t=v.at("a11"); t.multiplyBy(v.at("ay")); v.insert_or_assign("a12", t); trace_node("a12",t); }
{ Ctxt t=v.at("by"); t.multiplyBy(v.at("by")); v.insert_or_assign("b02", t); trace_node("b02",t); }
{ Ctxt t=v.at("bx"); t.multiplyBy(v.at("by")); v.insert_or_assign("b11", t); trace_node("b11",t); }
{ Ctxt t=v.at("bx"); t.multiplyBy(v.at("bx")); v.insert_or_assign("b20", t); trace_node("b20",t); }
{ Ctxt t=v.at("by"); t.multiplyBy(v.at("b02")); v.insert_or_assign("b03", t); trace_node("b03",t); }
{ Ctxt t=v.at("bx"); t.multiplyBy(v.at("b02")); v.insert_or_assign("b12", t); trace_node("b12",t); }
{ Ctxt t=v.at("bx"); t.multiplyBy(v.at("b11")); v.insert_or_assign("b21", t); trace_node("b21",t); }
{ Ctxt t=v.at("bx"); t.multiplyBy(v.at("b20")); v.insert_or_assign("b30", t); trace_node("b30",t); }
{ Ctxt t=v.at("b02"); t.multiplyBy(v.at("b02")); v.insert_or_assign("b04", t); trace_node("b04",t); }
{ Ctxt t=v.at("b02"); t.multiplyBy(v.at("b11")); v.insert_or_assign("b13", t); trace_node("b13",t); }
{ Ctxt t=v.at("b02"); t.multiplyBy(v.at("b20")); v.insert_or_assign("b22", t); trace_node("b22",t); }
{ Ctxt t=v.at("b11"); t.multiplyBy(v.at("b20")); v.insert_or_assign("b31", t); trace_node("b31",t); }
{ Ctxt t=v.at("b20"); t.multiplyBy(v.at("b20")); v.insert_or_assign("b40", t); trace_node("b40",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("a30"); u.multByConstant(97L); t+=u; }
{ Ctxt u=v.at("a21"); u.multByConstant(1L); t+=u; }
{ Ctxt u=v.at("a20"); u.multByConstant(94L); t+=u; }
{ Ctxt u=v.at("a12"); u.multByConstant(97L); t+=u; }
{ Ctxt u=v.at("a11"); u.multByConstant(94L); t+=u; }
{ Ctxt u=v.at("ax"); u.multByConstant(3L); t+=u; }
v.insert_or_assign("U0", t); trace_node("U0",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b30"); u.multByConstant(105L); t+=u; }
{ Ctxt u=v.at("b21"); u.multByConstant(156L); t+=u; }
{ Ctxt u=v.at("b20"); u.multByConstant(85L); t+=u; }
{ Ctxt u=v.at("b12"); u.multByConstant(82L); t+=u; }
{ Ctxt u=v.at("b11"); u.multByConstant(124L); t+=u; }
{ Ctxt u=v.at("bx"); u.multByConstant(44L); t+=u; }
{ Ctxt u=v.at("b03"); u.multByConstant(67L); t+=u; }
{ Ctxt u=v.at("b02"); u.multByConstant(133L); t+=u; }
{ Ctxt u=v.at("by"); u.multByConstant(145L); t+=u; }
v.insert_or_assign("H0_40", t); trace_node("H0_40",t); }
{ Ctxt t=v.at("b40"); t.multiplyBy(v.at("H0_40")); v.insert_or_assign("T0_40", t); trace_node("T0_40",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b11"); u.multByConstant(177L); t+=u; }
{ Ctxt u=v.at("bx"); u.multByConstant(47L); t+=u; }
{ Ctxt u=v.at("by"); u.multByConstant(158L); t+=u; }
v.insert_or_assign("H0_22", t); trace_node("H0_22",t); }
{ Ctxt t=v.at("b22"); t.multiplyBy(v.at("H0_22")); v.insert_or_assign("T0_22", t); trace_node("T0_22",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b40"); u.multByConstant(131L); t+=u; }
{ Ctxt u=v.at("b31"); u.multByConstant(132L); t+=u; }
{ Ctxt u=v.at("b30"); u.multByConstant(161L); t+=u; }
{ Ctxt u=v.at("b22"); u.multByConstant(14L); t+=u; }
{ Ctxt u=v.at("b21"); u.multByConstant(192L); t+=u; }
{ Ctxt u=v.at("b20"); u.multByConstant(77L); t+=u; }
{ Ctxt u=v.at("b13"); u.multByConstant(177L); t+=u; }
{ Ctxt u=v.at("b12"); u.multByConstant(110L); t+=u; }
{ Ctxt u=v.at("b11"); u.multByConstant(23L); t+=u; }
{ Ctxt u=v.at("bx"); u.multByConstant(169L); t+=u; }
{ Ctxt u=v.at("T0_40"); u.multByConstant(1L); t+=u; }
{ Ctxt u=v.at("T0_22"); u.multByConstant(1L); t+=u; }
v.insert_or_assign("V0", t); trace_node("V0",t); }
{ Ctxt t=v.at("U0"); t.multiplyBy(v.at("V0")); v.insert_or_assign("Z0", t); trace_node("Z0",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("a30"); u.multByConstant(96L); t+=u; }
{ Ctxt u=v.at("a21"); u.multByConstant(96L); t+=u; }
{ Ctxt u=v.at("a20"); u.multByConstant(2L); t+=u; }
{ Ctxt u=v.at("a11"); u.multByConstant(97L); t+=u; }
{ Ctxt u=v.at("ax"); u.multByConstant(95L); t+=u; }
v.insert_or_assign("U1", t); trace_node("U1",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b30"); u.multByConstant(79L); t+=u; }
{ Ctxt u=v.at("b21"); u.multByConstant(167L); t+=u; }
{ Ctxt u=v.at("b20"); u.multByConstant(104L); t+=u; }
{ Ctxt u=v.at("b12"); u.multByConstant(115L); t+=u; }
{ Ctxt u=v.at("b11"); u.multByConstant(45L); t+=u; }
{ Ctxt u=v.at("bx"); u.multByConstant(155L); t+=u; }
{ Ctxt u=v.at("b03"); u.multByConstant(63L); t+=u; }
{ Ctxt u=v.at("b02"); u.multByConstant(16L); t+=u; }
{ Ctxt u=v.at("by"); u.multByConstant(3L); t+=u; }
v.insert_or_assign("H1_40", t); trace_node("H1_40",t); }
{ Ctxt t=v.at("b40"); t.multiplyBy(v.at("H1_40")); v.insert_or_assign("T1_40", t); trace_node("T1_40",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b12"); u.multByConstant(130L); t+=u; }
{ Ctxt u=v.at("b11"); u.multByConstant(134L); t+=u; }
{ Ctxt u=v.at("bx"); u.multByConstant(164L); t+=u; }
{ Ctxt u=v.at("b03"); u.multByConstant(119L); t+=u; }
{ Ctxt u=v.at("b02"); u.multByConstant(157L); t+=u; }
{ Ctxt u=v.at("by"); u.multByConstant(25L); t+=u; }
v.insert_or_assign("H1_22", t); trace_node("H1_22",t); }
{ Ctxt t=v.at("b22"); t.multiplyBy(v.at("H1_22")); v.insert_or_assign("T1_22", t); trace_node("T1_22",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b12"); u.multByConstant(167L); t+=u; }
{ Ctxt u=v.at("b11"); u.multByConstant(41L); t+=u; }
{ Ctxt u=v.at("bx"); u.multByConstant(181L); t+=u; }
{ Ctxt u=v.at("b03"); u.multByConstant(115L); t+=u; }
{ Ctxt u=v.at("b02"); u.multByConstant(187L); t+=u; }
{ Ctxt u=v.at("by"); u.multByConstant(1L); t+=u; }
v.insert_or_assign("H1_04", t); trace_node("H1_04",t); }
{ Ctxt t=v.at("b04"); t.multiplyBy(v.at("H1_04")); v.insert_or_assign("T1_04", t); trace_node("T1_04",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b40"); u.multByConstant(139L); t+=u; }
{ Ctxt u=v.at("b31"); u.multByConstant(154L); t+=u; }
{ Ctxt u=v.at("b30"); u.multByConstant(141L); t+=u; }
{ Ctxt u=v.at("b22"); u.multByConstant(116L); t+=u; }
{ Ctxt u=v.at("b21"); u.multByConstant(12L); t+=u; }
{ Ctxt u=v.at("b20"); u.multByConstant(140L); t+=u; }
{ Ctxt u=v.at("b13"); u.multByConstant(167L); t+=u; }
{ Ctxt u=v.at("b12"); u.multByConstant(18L); t+=u; }
{ Ctxt u=v.at("b11"); u.multByConstant(128L); t+=u; }
{ Ctxt u=v.at("bx"); u.multByConstant(15L); t+=u; }
{ Ctxt u=v.at("b04"); u.multByConstant(97L); t+=u; }
{ Ctxt u=v.at("b03"); u.multByConstant(26L); t+=u; }
{ Ctxt u=v.at("b02"); u.multByConstant(178L); t+=u; }
{ Ctxt u=v.at("by"); u.multByConstant(169L); t+=u; }
{ Ctxt u=v.at("T1_40"); u.multByConstant(1L); t+=u; }
{ Ctxt u=v.at("T1_22"); u.multByConstant(1L); t+=u; }
{ Ctxt u=v.at("T1_04"); u.multByConstant(1L); t+=u; }
v.insert_or_assign("V1", t); trace_node("V1",t); }
{ Ctxt t=v.at("U1"); t.multiplyBy(v.at("V1")); v.insert_or_assign("Z1", t); trace_node("Z1",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("a21"); u.multByConstant(97L); t+=u; }
{ Ctxt u=v.at("a11"); u.multByConstant(96L); t+=u; }
v.insert_or_assign("U2", t); trace_node("U2",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b30"); u.multByConstant(27L); t+=u; }
{ Ctxt u=v.at("b21"); u.multByConstant(63L); t+=u; }
{ Ctxt u=v.at("b20"); u.multByConstant(142L); t+=u; }
{ Ctxt u=v.at("b12"); u.multByConstant(115L); t+=u; }
{ Ctxt u=v.at("b11"); u.multByConstant(61L); t+=u; }
{ Ctxt u=v.at("bx"); u.multByConstant(110L); t+=u; }
{ Ctxt u=v.at("b02"); u.multByConstant(8L); t+=u; }
{ Ctxt u=v.at("by"); u.multByConstant(120L); t+=u; }
v.insert_or_assign("H2_40", t); trace_node("H2_40",t); }
{ Ctxt t=v.at("b40"); t.multiplyBy(v.at("H2_40")); v.insert_or_assign("T2_40", t); trace_node("T2_40",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("bx"); u.multByConstant(165L); t+=u; }
v.insert_or_assign("H2_22", t); trace_node("H2_22",t); }
{ Ctxt t=v.at("b22"); t.multiplyBy(v.at("H2_22")); v.insert_or_assign("T2_22", t); trace_node("T2_22",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b40"); u.multByConstant(99L); t+=u; }
{ Ctxt u=v.at("b31"); u.multByConstant(191L); t+=u; }
{ Ctxt u=v.at("b30"); u.multByConstant(67L); t+=u; }
{ Ctxt u=v.at("b22"); u.multByConstant(40L); t+=u; }
{ Ctxt u=v.at("b21"); u.multByConstant(158L); t+=u; }
{ Ctxt u=v.at("b20"); u.multByConstant(38L); t+=u; }
{ Ctxt u=v.at("b12"); u.multByConstant(58L); t+=u; }
{ Ctxt u=v.at("b11"); u.multByConstant(179L); t+=u; }
{ Ctxt u=v.at("bx"); u.multByConstant(96L); t+=u; }
{ Ctxt u=v.at("T2_40"); u.multByConstant(1L); t+=u; }
{ Ctxt u=v.at("T2_22"); u.multByConstant(1L); t+=u; }
v.insert_or_assign("V2", t); trace_node("V2",t); }
{ Ctxt t=v.at("U2"); t.multiplyBy(v.at("V2")); v.insert_or_assign("Z2", t); trace_node("Z2",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("a30"); u.multByConstant(161L); t+=u; }
{ Ctxt u=v.at("a20"); u.multByConstant(96L); t+=u; }
{ Ctxt u=v.at("ax"); u.multByConstant(129L); t+=u; }
v.insert_or_assign("U3", t); trace_node("U3",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b03"); u.multByConstant(88L); t+=u; }
{ Ctxt u=v.at("b02"); u.multByConstant(108L); t+=u; }
{ Ctxt u=v.at("by"); u.multByConstant(149L); t+=u; }
v.insert_or_assign("H3_04", t); trace_node("H3_04",t); }
{ Ctxt t=v.at("b04"); t.multiplyBy(v.at("H3_04")); v.insert_or_assign("T3_04", t); trace_node("T3_04",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("b04"); u.multByConstant(62L); t+=u; }
{ Ctxt u=v.at("b03"); u.multByConstant(32L); t+=u; }
{ Ctxt u=v.at("b02"); u.multByConstant(116L); t+=u; }
{ Ctxt u=v.at("by"); u.multByConstant(24L); t+=u; }
{ Ctxt u=v.at("one"); u.multByConstant(1L); t+=u; }
{ Ctxt u=v.at("T3_04"); u.multByConstant(1L); t+=u; }
v.insert_or_assign("V3", t); trace_node("V3",t); }
{ Ctxt t=v.at("U3"); t.multiplyBy(v.at("V3")); v.insert_or_assign("Z3", t); trace_node("Z3",t); }
{ Ctxt t(pk);
{ Ctxt u=v.at("Z0"); u.multByConstant(1L); t+=u; }
{ Ctxt u=v.at("Z1"); u.multByConstant(1L); t+=u; }
{ Ctxt u=v.at("Z2"); u.multByConstant(1L); t+=u; }
{ Ctxt u=v.at("Z3"); u.multByConstant(1L); t+=u; }
v.insert_or_assign("out", t); trace_node("out",t); }
return v.at("out"); }
int main(){Context c=ContextBuilder<BGV>().m(21845).p(193).r(1).bits(300).c(3).build(); SecKey s(c);s.GenSecKey(193,1);s.GenKeySWmatrix(2,1,0,0,193);const PubKey&pk=s;long n=c.getEA().size();std::vector<long>ax(n),ay(n),bx(n),by(n),want(n);long q=0;for(long x=0;x<=3;x++)for(long y=0;x+y<=3;y++)for(long u=0;u<=7;u++)for(long w=0;u+w<=7;w++){ax[q]=x;ay[q]=y;bx[q]=u;by[q]=w;want[q]=(5*(x+y)+u+w>=11 && 5*x+u>=3*(5*y+w));q++;}std::map<std::string,Ctxt>in;for(auto p:std::vector<std::pair<std::string,std::vector<long>>>{{"ax",ax},{"ay",ay},{"bx",bx},{"by",by}}){Ctxt z(pk);c.getEA().encrypt(z,pk,p.second);in.emplace(p.first,z);}Ctxt out=run(pk,in);{std::ofstream tf("native-dag-trace.csv");tf<<"node,prime_set,int_factor,bit_capacity\n";for(const auto&r:trace_rows)tf<<r<<"\n";}bool ok=eq(dec(c,s,out),want);std::ofstream f("correctness-matrix.json");f<<"{\n  \"status\": \""<<(ok?"PASS":"FAIL")<<"\",\n  \"tiered_states\": "<<q<<",\n  \"slots\": "<<n<<"\n}\n";std::cout<<(ok?"PASS":"FAIL")<<" states="<<q<<" slots="<<n<<"\n";return ok?0:2;}
