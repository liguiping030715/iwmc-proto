#include <helib/helib.h>
#include <map>
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
using namespace helib;
static long mp(long x){x%=193;return x<0?x+193:x;}
static std::vector<long> dec(const Context&c,const SecKey&s,const Ctxt&x){NTL::ZZX z;s.Decrypt(z,x);std::vector<long>v;c.getEA().decode(v,z);return v;}
static bool eq(const std::vector<long>&a,const std::vector<long>&b){for(size_t i=0;i<a.size();++i)if(mp(a[i])!=mp(b[i]))return false;return true;}
static IndexSet level(const Context& c,long d){IndexSet r=c.getCtxtPrimes(); long last=r.last()-d; for(long i=last+1;i<=r.last();++i)r.remove(i); return r;}
static Ctxt normalize(Ctxt x,const IndexSet&t){if(x.getPrimeSet()!=t)x.modDownFixed(t);x.factorAlignFixed(1);return x;}
static Ctxt fixed_mul(Ctxt a,Ctxt b,const IndexSet&t){a=normalize(a,t);b=normalize(b,t);a.multiplyByFixed(b,t);a.reLinearizeFixed(t);a.factorAlignFixed(1);return a;}
static Ctxt lazy_mul(Ctxt a,Ctxt b,const IndexSet&t){a=normalize(a,t);b=normalize(b,t);a.multiplyByFixed(b,t);a.factorAlignFixed(1);return a;}
static Ctxt run_fixed_lazy(const PubKey&pk,const std::map<std::string,Ctxt>&in){std::map<std::string,Ctxt>v=in; const Context& c=pk.getContext();
{ Ctxt t(pk); t.addConstant(NTL::ZZX(1)); v.insert_or_assign("one",normalize(t,level(c,0))); }
{ Ctxt t=fixed_mul(v.at("ax"),v.at("ax"),level(c,1)); v.insert_or_assign("a20",t); }
{ Ctxt t=fixed_mul(v.at("ax"),v.at("ay"),level(c,1)); v.insert_or_assign("a11",t); }
{ Ctxt t=fixed_mul(v.at("a20"),v.at("ax"),level(c,2)); v.insert_or_assign("a30",t); }
{ Ctxt t=fixed_mul(v.at("a11"),v.at("ax"),level(c,2)); v.insert_or_assign("a21",t); }
{ Ctxt t=fixed_mul(v.at("a11"),v.at("ay"),level(c,2)); v.insert_or_assign("a12",t); }
{ Ctxt t=fixed_mul(v.at("by"),v.at("by"),level(c,1)); v.insert_or_assign("b02",t); }
{ Ctxt t=fixed_mul(v.at("bx"),v.at("by"),level(c,1)); v.insert_or_assign("b11",t); }
{ Ctxt t=fixed_mul(v.at("bx"),v.at("bx"),level(c,1)); v.insert_or_assign("b20",t); }
{ Ctxt t=fixed_mul(v.at("by"),v.at("b02"),level(c,2)); v.insert_or_assign("b03",t); }
{ Ctxt t=fixed_mul(v.at("bx"),v.at("b02"),level(c,2)); v.insert_or_assign("b12",t); }
{ Ctxt t=fixed_mul(v.at("bx"),v.at("b11"),level(c,2)); v.insert_or_assign("b21",t); }
{ Ctxt t=fixed_mul(v.at("bx"),v.at("b20"),level(c,2)); v.insert_or_assign("b30",t); }
{ Ctxt t=fixed_mul(v.at("b02"),v.at("b02"),level(c,2)); v.insert_or_assign("b04",t); }
{ Ctxt t=fixed_mul(v.at("b02"),v.at("b11"),level(c,2)); v.insert_or_assign("b13",t); }
{ Ctxt t=fixed_mul(v.at("b02"),v.at("b20"),level(c,2)); v.insert_or_assign("b22",t); }
{ Ctxt t=fixed_mul(v.at("b11"),v.at("b20"),level(c,2)); v.insert_or_assign("b31",t); }
{ Ctxt t=fixed_mul(v.at("b20"),v.at("b20"),level(c,2)); v.insert_or_assign("b40",t); }
{ const IndexSet target=level(c,2); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("a30"),target); u.scalarMulFixed(97L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("a21"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("a20"),target); u.scalarMulFixed(94L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("a12"),target); u.scalarMulFixed(97L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("a11"),target); u.scalarMulFixed(94L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("ax"),target); u.scalarMulFixed(3L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("U0",t); }
{ const IndexSet target=level(c,2); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b30"),target); u.scalarMulFixed(105L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b21"),target); u.scalarMulFixed(156L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b20"),target); u.scalarMulFixed(85L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b12"),target); u.scalarMulFixed(82L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b11"),target); u.scalarMulFixed(124L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("bx"),target); u.scalarMulFixed(44L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b03"),target); u.scalarMulFixed(67L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b02"),target); u.scalarMulFixed(133L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("by"),target); u.scalarMulFixed(145L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("H0_40",t); }
{ Ctxt t=fixed_mul(v.at("b40"),v.at("H0_40"),level(c,3)); v.insert_or_assign("T0_40",t); }
{ const IndexSet target=level(c,1); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b11"),target); u.scalarMulFixed(177L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("bx"),target); u.scalarMulFixed(47L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("by"),target); u.scalarMulFixed(158L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("H0_22",t); }
{ Ctxt t=fixed_mul(v.at("b22"),v.at("H0_22"),level(c,3)); v.insert_or_assign("T0_22",t); }
{ const IndexSet target=level(c,3); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b40"),target); u.scalarMulFixed(131L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b31"),target); u.scalarMulFixed(132L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b30"),target); u.scalarMulFixed(161L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b22"),target); u.scalarMulFixed(14L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b21"),target); u.scalarMulFixed(192L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b20"),target); u.scalarMulFixed(77L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b13"),target); u.scalarMulFixed(177L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b12"),target); u.scalarMulFixed(110L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b11"),target); u.scalarMulFixed(23L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("bx"),target); u.scalarMulFixed(169L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("T0_40"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("T0_22"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("V0",t); }
{ Ctxt t=lazy_mul(v.at("U0"),v.at("V0"),level(c,4)); v.insert_or_assign("Z0",t); }
{ const IndexSet target=level(c,2); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("a30"),target); u.scalarMulFixed(96L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("a21"),target); u.scalarMulFixed(96L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("a20"),target); u.scalarMulFixed(2L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("a11"),target); u.scalarMulFixed(97L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("ax"),target); u.scalarMulFixed(95L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("U1",t); }
{ const IndexSet target=level(c,2); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b30"),target); u.scalarMulFixed(79L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b21"),target); u.scalarMulFixed(167L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b20"),target); u.scalarMulFixed(104L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b12"),target); u.scalarMulFixed(115L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b11"),target); u.scalarMulFixed(45L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("bx"),target); u.scalarMulFixed(155L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b03"),target); u.scalarMulFixed(63L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b02"),target); u.scalarMulFixed(16L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("by"),target); u.scalarMulFixed(3L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("H1_40",t); }
{ Ctxt t=fixed_mul(v.at("b40"),v.at("H1_40"),level(c,3)); v.insert_or_assign("T1_40",t); }
{ const IndexSet target=level(c,2); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b12"),target); u.scalarMulFixed(130L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b11"),target); u.scalarMulFixed(134L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("bx"),target); u.scalarMulFixed(164L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b03"),target); u.scalarMulFixed(119L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b02"),target); u.scalarMulFixed(157L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("by"),target); u.scalarMulFixed(25L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("H1_22",t); }
{ Ctxt t=fixed_mul(v.at("b22"),v.at("H1_22"),level(c,3)); v.insert_or_assign("T1_22",t); }
{ const IndexSet target=level(c,2); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b12"),target); u.scalarMulFixed(167L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b11"),target); u.scalarMulFixed(41L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("bx"),target); u.scalarMulFixed(181L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b03"),target); u.scalarMulFixed(115L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b02"),target); u.scalarMulFixed(187L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("by"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("H1_04",t); }
{ Ctxt t=fixed_mul(v.at("b04"),v.at("H1_04"),level(c,3)); v.insert_or_assign("T1_04",t); }
{ const IndexSet target=level(c,3); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b40"),target); u.scalarMulFixed(139L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b31"),target); u.scalarMulFixed(154L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b30"),target); u.scalarMulFixed(141L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b22"),target); u.scalarMulFixed(116L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b21"),target); u.scalarMulFixed(12L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b20"),target); u.scalarMulFixed(140L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b13"),target); u.scalarMulFixed(167L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b12"),target); u.scalarMulFixed(18L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b11"),target); u.scalarMulFixed(128L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("bx"),target); u.scalarMulFixed(15L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b04"),target); u.scalarMulFixed(97L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b03"),target); u.scalarMulFixed(26L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b02"),target); u.scalarMulFixed(178L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("by"),target); u.scalarMulFixed(169L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("T1_40"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("T1_22"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("T1_04"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("V1",t); }
{ Ctxt t=lazy_mul(v.at("U1"),v.at("V1"),level(c,4)); v.insert_or_assign("Z1",t); }
{ const IndexSet target=level(c,2); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("a21"),target); u.scalarMulFixed(97L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("a11"),target); u.scalarMulFixed(96L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("U2",t); }
{ const IndexSet target=level(c,2); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b30"),target); u.scalarMulFixed(27L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b21"),target); u.scalarMulFixed(63L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b20"),target); u.scalarMulFixed(142L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b12"),target); u.scalarMulFixed(115L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b11"),target); u.scalarMulFixed(61L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("bx"),target); u.scalarMulFixed(110L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b02"),target); u.scalarMulFixed(8L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("by"),target); u.scalarMulFixed(120L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("H2_40",t); }
{ Ctxt t=fixed_mul(v.at("b40"),v.at("H2_40"),level(c,3)); v.insert_or_assign("T2_40",t); }
{ const IndexSet target=level(c,0); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("bx"),target); u.scalarMulFixed(165L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("H2_22",t); }
{ Ctxt t=fixed_mul(v.at("b22"),v.at("H2_22"),level(c,3)); v.insert_or_assign("T2_22",t); }
{ const IndexSet target=level(c,3); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b40"),target); u.scalarMulFixed(99L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b31"),target); u.scalarMulFixed(191L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b30"),target); u.scalarMulFixed(67L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b22"),target); u.scalarMulFixed(40L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b21"),target); u.scalarMulFixed(158L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b20"),target); u.scalarMulFixed(38L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b12"),target); u.scalarMulFixed(58L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b11"),target); u.scalarMulFixed(179L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("bx"),target); u.scalarMulFixed(96L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("T2_40"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("T2_22"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("V2",t); }
{ Ctxt t=lazy_mul(v.at("U2"),v.at("V2"),level(c,4)); v.insert_or_assign("Z2",t); }
{ const IndexSet target=level(c,2); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("a30"),target); u.scalarMulFixed(161L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("a20"),target); u.scalarMulFixed(96L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("ax"),target); u.scalarMulFixed(129L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("U3",t); }
{ const IndexSet target=level(c,2); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b03"),target); u.scalarMulFixed(88L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b02"),target); u.scalarMulFixed(108L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("by"),target); u.scalarMulFixed(149L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("H3_04",t); }
{ Ctxt t=fixed_mul(v.at("b04"),v.at("H3_04"),level(c,3)); v.insert_or_assign("T3_04",t); }
{ const IndexSet target=level(c,3); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("b04"),target); u.scalarMulFixed(62L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b03"),target); u.scalarMulFixed(32L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("b02"),target); u.scalarMulFixed(116L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("by"),target); u.scalarMulFixed(24L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("one"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("T3_04"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("V3",t); }
{ Ctxt t=lazy_mul(v.at("U3"),v.at("V3"),level(c,4)); v.insert_or_assign("Z3",t); }
{ const IndexSet target=level(c,4); Ctxt t(pk); bool first=true;
{ Ctxt u=normalize(v.at("Z0"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("Z1"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("Z2"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
{ Ctxt u=normalize(v.at("Z3"),target); u.scalarMulFixed(1L); if(first){t=u;first=false;}else t.addFixed(u,1); }
v.insert_or_assign("out",t); }
Ctxt final=v.at("out"); final.reLinearizeFixed(level(c,4)); final.factorAlignFixed(1); return final; }
int main(){Context c=ContextBuilder<BGV>().m(21845).p(193).r(1).bits(300).c(3).build(); SecKey s(c);s.GenSecKey(193,1);s.GenKeySWmatrix(2,1,0,0,193);const PubKey&pk=s;long n=c.getEA().size();std::vector<long>ax(n),ay(n),bx(n),by(n),want(n);long q=0;for(long x=0;x<=3;x++)for(long y=0;x+y<=3;y++)for(long u=0;u<=7;u++)for(long w=0;u+w<=7;w++){ax[q]=x;ay[q]=y;bx[q]=u;by[q]=w;want[q]=(5*(x+y)+u+w>=11 && 5*x+u>=3*(5*y+w));q++;}std::map<std::string,Ctxt>in;for(auto p:std::vector<std::pair<std::string,std::vector<long>>>{{"ax",ax},{"ay",ay},{"bx",bx},{"by",by}}){Ctxt z(pk);c.getEA().encrypt(z,pk,p.second);in.emplace(p.first,z);}try{Ctxt r=run_fixed_lazy(pk,in);bool ok=eq(dec(c,s,r),want);std::cout<<(ok?"PASS":"FAIL")<<" fixed-lazy states="<<q<<"\n";return ok?0:2;}catch(const std::exception&e){std::cerr<<"EXCEPTION "<<e.what()<<"\n";return 3;}}
