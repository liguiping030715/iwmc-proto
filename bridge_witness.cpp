#include "iwmc_he_core.hpp"
#include <helib/JsonWrapper.h>
#include <helib/sample.h>
#include <NTL/BasicThreadPool.h>
#include "json.hpp"
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>

using nlohmann::json;
using namespace iwmc;

json read_json(const std::string& path)
{
  std::ifstream in(path);
  require(in.good(), "cannot open JSON input " + path);
  json result; in >> result; return result;
}

helib::DoubleCRT part(const json& ciphertext, long index, const helib::Context& context)
{
  std::istringstream in(ciphertext.at("content").at("parts").at(index).at("DoubleCRT").dump());
  return helib::DoubleCRT::readFromJSON(in, context);
}

NTL::ZZX large_poly(const helib::zzX& input)
{
  NTL::ZZX out;
  for (long i=0;i<input.length();++i) NTL::SetCoeff(out,i,input[i]);
  return out;
}

bool same_poly(const helib::DoubleCRT& left, const helib::DoubleCRT& right)
{
  NTL::ZZX a,b; left.toPoly(a); right.toPoly(b); return a==b;
}

void write_json(const std::string& path, const json& value)
{
  std::ofstream out(path); require(out.good(), "cannot open JSON output");
  out << value.dump(2) << '\n';
}

int main(int argc, char** argv)
{
  try {
    require(argc==6, "usage: iwmc_witness A|B single|dual output-dir public-key-dir E-matrix-dir");
    const std::string profile=argv[1], variant=argv[2], outdir=argv[3];
    const bool large=profile=="A";
    require(large||profile=="B", "bad profile");
    require(variant=="single"||variant=="dual", "bad variant");
    NTL::SetNumThreads(1);
    auto context=build_context(large?65535:21845,large?12:8,large?494:300,large?3:6);
    const long n=context.getPhiM(), slots=context.getEA().size(), t=modulus(context.getR());
    const long count=variant=="single"?1:2;
    const auto Q=context.productOfPrimes(context.getCtxtPrimes());
    require(NTL::rem(Q,t)==1, "unexpected BGV message factor");
    std::filesystem::create_directories(outdir);
    const std::string pkpath=std::string(argv[4])+"/pk-"+profile+".json";
    std::ifstream pkstream(pkpath);
    require(pkstream.good(), "cannot load public key");
    auto public_key=helib::PubKey::readFromJSON(pkstream,context);
    const auto pkdoc=read_json(pkpath).at("content").at("pubEncrKey");
    const auto pk0=part(pkdoc,0,context), pk1=part(pkdoc,1,context);
    std::vector<std::int16_t> E(n*slots);
    const std::string matrixpath=std::string(argv[5])+"/E-"+profile+".i16";
    std::ifstream matrix(matrixpath,std::ios::binary);
    matrix.read(reinterpret_cast<char*>(E.data()),E.size()*sizeof(E[0]));
    require(matrix.good()&&matrix.peek()==EOF, "bad E matrix shape");
    std::mt19937_64 label_rng(20261121);
    std::vector<long> positive(slots), negative(slots);
    for(long j=0;j<slots;++j) {
      const long value=label_rng()%3;
      positive[j]=value==2; negative[j]=value==0;
    }
    std::vector<std::int64_t> core;
    core.reserve(3*count*n+2*slots);
    json report={{"profile",profile},{"variant",variant},{"n",n},{"m",context.getM()},
                 {"slots",slots},{"t",t},{"ciphertexts",count},
                 {"scope","Public synthetic benchmark, deterministic coin replay diagnostic. Not a production randomness-capture interface."},
                 {"ciphertext_checks",json::array()}};
    std::vector<long> primes;
    for(long index:context.getCtxtPrimes()) primes.push_back(context.ithPrime(index));
    report["primes"]=primes;
    for(long crypt=0;crypt<count;++crypt) {
      std::vector<long> z(slots), encoded_slots(slots), Ez(n);
      for(long j=0;j<slots;++j) {
        z[j]=count==1?positive[j]-negative[j]:(crypt==0?positive[j]+negative[j]:positive[j]);
        encoded_slots[j]=residue(z[j],t);
        for(long k=0;k<n;++k) Ez[k]+=z[j]*E[j*n+k];
      }
      NTL::ZZX encoded;
      context.getEA().encode(encoded,encoded_slots);
      // Seed reuse occurs only inside this deterministic diagnostic, to
      // recover and independently check native Encrypt's randomness.
      const long replay_seed=202611210000L+count*100+crypt;
      NTL::SetSeed(NTL::to_ZZ(replay_seed));
      helib::Ctxt ciphertext(public_key);
      public_key.Encrypt(ciphertext,encoded);
      const auto doc=json::parse(ciphertext.writeToJSON().toString());
      write_json(outdir+"/cipher-"+std::to_string(crypt)+".json",doc);
      NTL::SetSeed(NTL::to_ZZ(replay_seed));
      helib::zzX rsmall,e0small,e1small;
      helib::sampleSmallBounded(rsmall,context);
      const double sd=NTL::to_double(context.getStdev())*std::sqrt(context.getM());
      helib::sampleGaussianBounded(e0small,context,sd);
      helib::sampleGaussianBounded(e1small,context,sd);
      NTL::ZZX r=large_poly(rsmall),e0=large_poly(e0small),e1=large_poly(e1small),message;
      helib::balanced_MulMod(message,encoded,1,t);
      helib::DoubleCRT rd(r,context,context.getCtxtPrimes());
      helib::DoubleCRT e0d(e0,context,context.getCtxtPrimes()),e1d(e1,context,context.getCtxtPrimes());
      e0d*=t; e1d*=t;
      auto expected0=pk0, expected1=pk1;
      expected0*=rd; expected1*=rd;
      expected0+=e0d; expected1+=e1d;
      expected0+=helib::DoubleCRT(message,context,context.getCtxtPrimes());
      require(same_poly(expected0,part(doc,0,context)), "native c0 coin replay mismatch");
      require(same_poly(expected1,part(doc,1,context)), "native c1 coin replay mismatch");
      NTL::ZZX eprime;
      NTL::ZZ u_squared;
      long u_inf=0;
      for(long j=0;j<n;++j) {
        const long a=NTL::conv<long>(NTL::coeff(message,j));
        require(std::abs(a)<=t/2, "unbalanced native message");
        require((Ez[j]-a)%t==0, "E lift does not match native encoding");
        const long u=(Ez[j]-a)/t;
        u_squared+=NTL::ZZ(u)*u; u_inf=std::max(u_inf,std::abs(u));
        NTL::SetCoeff(eprime,j,NTL::coeff(e0,j)-u);
      }
      const long u_bound=large?3052:1551;
      require(u_squared<=NTL::ZZ(u_bound)*u_bound, "certified quotient bound exceeded");
      json norms=json::array();
      for(const auto* poly:{&r,&eprime,&e1}) {
        NTL::ZZ sq;
        for(long j=0;j<n;++j) {
          const auto x=NTL::coeff(*poly,j);
          core.push_back(NTL::conv<long>(x)); sq+=x*x;
        }
        std::ostringstream norm; norm<<sq; norms.push_back(norm.str());
      }
      std::ostringstream usq; usq<<u_squared;
      report["ciphertext_checks"].push_back({{"index",crypt},{"native_c0_match",true},
          {"native_c1_match",true},{"u_squared",usq.str()},{"u_linf",u_inf},
          {"witness_norms_squared_r_eprime_e1",norms},{"replay_seed_public",replay_seed}});
    }
    for(long x:positive) core.push_back(x);
    for(long x:negative) core.push_back(x);
    const std::string corepath=outdir+"/core.bin";
    std::ofstream binary(corepath,std::ios::binary);
    binary.write(reinterpret_cast<const char*>(core.data()),core.size()*sizeof(core[0]));
    require(binary.good(), "cannot write core witness");
    report["core_coefficients"]=core.size(); report["core_binary_bytes"]=core.size()*sizeof(core[0]);
    report["all_native_equations_passed"]=true;
    write_json(outdir+"/witness-audit.json",report);
    std::cout<<"PASS profile="<<profile<<" variant="<<variant<<" native_ciphertexts="<<count
             <<" core_coefficients="<<core.size()<<" replay_exact=1\n";
  } catch(const std::exception& error) { std::cerr<<"ERROR "<<error.what()<<'\n'; return 1; }
}
