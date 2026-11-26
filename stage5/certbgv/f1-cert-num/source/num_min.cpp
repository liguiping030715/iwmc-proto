// Independent E0 harness.  It links an unmodified HElib 2.3.0 installation.
// The only local header changes are read-only audit accessors copied from P2.3.
#include <helib/helib.h>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>

using helib::Ctxt;
using helib::Context;
using helib::PubKey;
using helib::SecKey;

namespace {
constexpr long P = 193;
struct Counters { long ctc = 0, relin = 0, ptc = 0; long depth = 0; };
struct Node { std::string name; long depth; };

// Rows are y-degree 0..6, columns are x-degree 0..10.  They are the frozen
// exact rational expansion reduced modulo 193, not fitted from HE outputs.
constexpr long A[7][11] = {
 // The x^9, x^9y and x^10 coefficients are evaluated only in high_tail.
 {0,117,82,46,71,105,128,175,181,0,0},
 {0,81,56,94,60,182,38,58,100,0,0},
 {0,159,54,68,84,50,74,167,116,0,0},
 {0,104,129,21,32,118,57,118,0,0,0},
 {0,139,146,121,183,189,187,0,0,0,0},
 {0,7,100,95,176,8,0,0,0,0,0},
 {0,154,168,154,103,0,0,0,0,0,0}
};

long modp(long x) { x %= P; return x < 0 ? x + P : x; }
long oracle(long x, long y) { return (x + y >= 5 && x >= 3*y) ? 1 : 0; }

void trace(std::ofstream& out, const std::string& name, const Ctxt& c, long depth,
           const Counters& n)
{
  out << name << ',' << depth << ',' << n.ctc << ',' << n.relin << ',' << n.ptc << ','
      << c.getPrimeSet().card() << ',' << c.logOfPrimeSet()/std::log(2.0) << ','
      << c.getIntFactorForAudit() << ',' << c.getPtxtSpace() << ',' << c.bitCapacity() << ','
      << std::log2(NTL::to_double(c.getNoiseBound())) << ','
      << c.getPartsForAudit().size() << '\n';
}

void mul(Ctxt& a, const Ctxt& b, Counters& n, long da, long db,
         long& out_depth, std::ofstream& tr, const std::string& name)
{
  a.multiplyBy(b);
  ++n.ctc;
  a.reLinearize();
  ++n.relin;
  out_depth = 1 + std::max(da, db);
  n.depth = std::max(n.depth, out_depth);
  trace(tr, name, a, out_depth, n);
}

Ctxt linear_combo(const PubKey& pk, const std::vector<Ctxt>& xp, const long row[11],
                  Counters& n)
{
  Ctxt out(pk);
  for (long i = 1; i <= 10; ++i) {
    if (row[i] == 0) continue;
    Ctxt t = xp[i];
    t.multByConstant(row[i]);
    ++n.ptc;
    out += t;
  }
  return out;
}

Ctxt joint_d5(const PubKey& pk, const Ctxt& x, const Ctxt& y, Counters& n,
              std::ofstream& tr)
{
  std::vector<Ctxt> xp(11, Ctxt(pk)), yp(7, Ctxt(pk));
  long xd[11] = {}, yd[7] = {};
  xp[1]=x; yp[1]=y;
  xp[2]=x; mul(xp[2], x, n, 0, 0, xd[2], tr, "x2");
  xp[3]=xp[2]; mul(xp[3], x, n, xd[2], 0, xd[3], tr, "x3");
  xp[4]=xp[2]; mul(xp[4], xp[2], n, xd[2], xd[2], xd[4], tr, "x4");
  xp[5]=xp[4]; mul(xp[5], x, n, xd[4], 0, xd[5], tr, "x5");
  xp[6]=xp[3]; mul(xp[6], xp[3], n, xd[3], xd[3], xd[6], tr, "x6");
  xp[7]=xp[4]; mul(xp[7], xp[3], n, xd[4], xd[3], xd[7], tr, "x7");
  xp[8]=xp[4]; mul(xp[8], xp[4], n, xd[4], xd[4], xd[8], tr, "x8");
  yp[2]=y; mul(yp[2], y, n, 0, 0, yd[2], tr, "y2");
  yp[3]=yp[2]; mul(yp[3], y, n, yd[2], 0, yd[3], tr, "y3");
  yp[4]=yp[2]; mul(yp[4], yp[2], n, yd[2], yd[2], yd[4], tr, "y4");
  yp[5]=yp[4]; mul(yp[5], y, n, yd[4], 0, yd[5], tr, "y5");
  yp[6]=yp[3]; mul(yp[6], yp[3], n, yd[3], yd[3], yd[6], tr, "y6");

  Ctxt out = linear_combo(pk, xp, A[0], n); // A_0(x), degree at most 8 after tail removal.
  for (long j=1; j<=6; ++j) {
    Ctxt g=linear_combo(pk,xp,A[j],n); long gd=3; // all retained x powers have depth <=3
    long d=0; mul(g,yp[j],n,gd,yd[j],d,tr,"group_y"+std::to_string(j));
    out += g;
  }
  // The omitted three high terms are evaluated once by the shared tail.
  Ctxt xy=x; long xyd=0; mul(xy,y,n,0,0,xyd,tr,"xy");
  Ctxt tail=x; tail.multByConstant(long(69)); ++n.ptc;
  Ctxt t=xy; t.multByConstant(long(103)); ++n.ptc; tail+=t;
  t=xp[2]; t.multByConstant(long(184)); ++n.ptc; tail+=t;
  long taild=0; mul(tail,xp[8],n,1,xd[8],taild,tr,"high_tail"); out+=tail;
  trace(tr,"joint_output",out,4,n);
  return out;
}

std::vector<long> decode(const Context& c, const SecKey& sk, const Ctxt& ct)
{
  NTL::ZZX p; sk.Decrypt(p,ct); std::vector<long> v; c.getEA().decode(v,p); return v;
}

bool check(const std::vector<long>& got, const std::vector<long>& want, long count)
{ for(long i=0;i<count;++i) if(modp(got[i]) != want[i]) return false; return true; }

long centered_phase_bits(const Context& ctx, const SecKey& sk, const Ctxt& ct)
{
  const auto ps=ct.getPrimeSet();
  NTL::ZZX skpoly; sk.getSKeyForAudit(0).toPoly(skpoly,ps,false);
  helib::DoubleCRT phase(ctx,ps); phase += ct.getPartsForAudit()[0];
  for(std::size_t i=1;i<ct.getPartsForAudit().size();++i) {
    helib::DoubleCRT term(ct.getPartsForAudit()[i]);
    helib::DoubleCRT s(skpoly,ctx,ps);
    const long pow=ct.getPartsForAudit()[i].skHandle.getPowerOfS();
    if(pow>1) s.Exp(pow);
    term *= s; phase += term;
  }
  NTL::ZZX poly; phase.toPoly(poly,ps,false); const auto Q=ctx.productOfPrimes(ps); NTL::ZZ mx(0);
  for(long i=0;i<ctx.getPhiM();++i) { NTL::ZZ v=NTL::coeff(poly,i)%Q; if(v<0)v+=Q; if(2*v>Q)v-=Q; if(abs(v)>mx)mx=abs(v); }
  return mx==0 ? 0 : NTL::NumBits(mx);
}
}

int main(int argc, char** argv)
{
  const char* ledger = argc > 1 ? argv[1] : "actual-operation-ledger.csv";
  Context context=helib::ContextBuilder<helib::BGV>().m(21845).p(P).r(1).bits(300).c(3).build();
  setenv("IWMC_NUM_TRACE_LOG", "/home/liguiping/iwmc-stage5-fhe01-r1-cert-num/setup-raw-traces.log", 1);
  // Do not accept the default maxDegKswitch=3: D5 only needs s^2 -> s.
  // This yields one three-column matrix after the public-key RLWE sample.
  SecKey sk(context); sk.GenSecKey(193, 1); sk.GenKeySWmatrix(2, 1, 0, 0, 193); unsetenv("IWMC_NUM_TRACE_LOG"); const PubKey& pk=sk;
  std::ofstream tr(ledger); tr << "node,depth,ctct_mul,relinearize,ctpt_mul,prime_count,log2Q,intFactor,ptxtSpace,bitCapacity,log2NoiseBound,parts\n";
  const long slots=context.getEA().size();
  std::vector<long> xv(slots),yv(slots),want(slots);
  long at=0; for(long x=0;x<=10;++x) for(long y=0;y+x<=10;++y) { xv[at]=x;yv[at]=y;want[at]=oracle(x,y);++at; }
  Ctxt x(pk),y(pk); context.getEA().encrypt(x,pk,xv); context.getEA().encrypt(y,pk,yv);
  Counters direct; Ctxt direct_ct=joint_d5(pk,x,y,direct,tr); bool direct_ok=check(decode(context,sk,direct_ct),want,at);
  std::cout << "direct_66=" << direct_ok << " joint_ctct=" << direct.ctc << " joint_depth=" << direct.depth << "\n";

  std::vector<std::vector<long>> zin(10,std::vector<long>(slots));
  for(long s=0;s<at;++s) { for(long i=0;i<xv[s];++i) zin[i][s]=1; for(long i=0;i<yv[s];++i) zin[xv[s]+i][s]=-1; }
  std::vector<Ctxt> z; for(long i=0;i<10;++i) { z.emplace_back(pk); context.getEA().encrypt(z.back(),pk,zin[i]); }
  Counters full; Ctxt V(pk),L(pk); long full_depth=0;
  for(long i=0;i<10;++i) { L+=z[i]; Ctxt sq=z[i]; long sd=0; mul(sq,z[i],full,0,0,sd,tr,"input_square_"+std::to_string(i)); V+=sq; full_depth=std::max(full_depth,sd); }
  Ctxt H=V; H+=L; H.multByConstant(long(97)); ++full.ptc; // inv2 mod 193
  Ctxt N=V; N-=L; N.multByConstant(long(97)); ++full.ptc;
  Ctxt out=joint_d5(pk,H,N,full,tr); bool full_ok=check(decode(context,sk,out),want,at);
  std::cout << "full_10party_66=" << full_ok << " total_ctct=" << full.ctc << " total_depth=" << (full_depth+4)
            << " final_primeSet=" << out.getPrimeSet() << " final_primes=" << out.getPrimeSet().card() << " final_log2Q=" << out.logOfPrimeSet()/std::log(2.0)
            << " intFactor=" << out.getIntFactorForAudit() << " bitCapacity=" << out.bitCapacity()
            << " centered_phase_bits=" << centered_phase_bits(context,sk,out) << "\n";
  return (direct_ok && full_ok && direct.ctc==20 && full.ctc==30) ? 0 : 2;
}
