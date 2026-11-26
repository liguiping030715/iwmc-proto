#include "iwmc_he_core.hpp"
#include "json.hpp"
#include <NTL/BasicThreadPool.h>
#include <NTL/lzz_pX.h>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>

extern "C" {
void *iwmc_xof_create(const std::uint8_t[32],std::uint64_t,std::uint64_t,std::uint64_t);
std::uint64_t iwmc_xof_next(void*);
void iwmc_xof_destroy(void*);
}
using namespace iwmc;
using nlohmann::json;

long center128(__int128 x,long q)
{
  x%=q; if(x<0) x+=q; if(2*x>q) x-=q; return static_cast<long>(x);
}

json load(const std::string& path)
{
  std::ifstream in(path); require(in.good(),"cannot load "+path);
  json value; in>>value; return value;
}

NTL::ZZX extract(const json& ct,long part,const helib::Context& context)
{
  std::istringstream stream(ct.at("content").at("parts").at(part).at("DoubleCRT").dump());
  auto value=helib::DoubleCRT::readFromJSON(stream,context);
  NTL::ZZX result; value.toPoly(result); return result;
}

void write64(std::ostream& out,std::int64_t value)
{ out.write(reinterpret_cast<const char*>(&value),sizeof(value)); }

int main(int argc,char**argv)
{
  try {
    require(argc==8,"usage: iwmc_project A|B single|dual dir key-dir E-dir challenge-file output-file");
    const std::string profile=argv[1],variant=argv[2],dir=argv[3];
    const bool large=profile=="A";
    require(large||profile=="B","bad profile");
    require(variant=="single"||variant=="dual","bad variant");
    const long crypts=variant=="single"?1:2;
    NTL::SetNumThreads(1);
    auto context=build_context(large?65535:21845,large?12:8,large?494:300,large?3:6);
    const long n=context.getPhiM(),slots=context.getEA().size(),t=modulus(context.getR());
    const long core_count=3*crypts*n+2*slots;
    auto pk=load(std::string(argv[4])+"/pk-"+profile+".json").at("content").at("pubEncrKey");
    std::array<NTL::ZZX,2> pks={extract(pk,0,context),extract(pk,1,context)};
    std::vector<std::array<NTL::ZZX,2>> cts;
    for(long c=0;c<crypts;c++) {
      auto ct=load(dir+"/cipher-"+std::to_string(c)+".json");
      cts.push_back({extract(ct,0,context),extract(ct,1,context)});
    }
    std::vector<std::int16_t> E(n*slots);
    std::ifstream matrix(std::string(argv[5])+"/E-"+profile+".i16",std::ios::binary);
    matrix.read(reinterpret_cast<char*>(E.data()),E.size()*sizeof(E[0]));
    require(matrix.good()&&matrix.peek()==EOF,"bad encoding matrix");
    std::array<std::uint8_t,32> seed;
    std::ifstream challenge(argv[6],std::ios::binary);
    challenge.read(reinterpret_cast<char*>(seed.data()),seed.size());
    require(challenge.good()&&challenge.peek()==EOF,"bad challenge size");
    const long rows=6*context.getCtxtPrimes().card()*crypts;
    std::ofstream output(argv[7],std::ios::binary);
    require(output.good(),"cannot open projection output");
    write64(output,0x49574d4350524f4aLL); write64(output,rows); write64(output,core_count);
    long row=0,prime_number=0;
    for(long index:context.getCtxtPrimes()) {
      const long q=context.ithPrime(index);
      NTL::zz_pPush push(q);
      NTL::zz_pX f,g[2]; NTL::conv(f,context.getZMStar().getPhimX());
      NTL::zz_pXModulus modulus(f);
      for(long b=0;b<2;b++) NTL::conv(g[b],pks[b]);
      NTL::zz_pXMultiplier multipliers[2]={NTL::zz_pXMultiplier(g[0],modulus),NTL::zz_pXMultiplier(g[1],modulus)};
      for(long c=0;c<crypts;c++) for(long repetition=0;repetition<3;repetition++) {
        auto *xof=iwmc_xof_create(seed.data(),c,prime_number,repetition);
        require(xof!=nullptr,"cannot initialize projection XOF");
        const std::uint64_t mask=(std::uint64_t(1)<<NTL::NumBits(q))-1;
        NTL::vec_zz_p alpha,weights[2]; alpha.SetLength(n);
        std::vector<long> ac(n),ew(slots),errorw(n);
        for(long j=0;j<n;j++) {
          std::uint64_t value;
          do {value=iwmc_xof_next(xof)&mask;} while(value>=static_cast<std::uint64_t>(q));
          alpha[j]=NTL::to_zz_p(value); ac[j]=center128(value,q);
          errorw[j]=center128(static_cast<__int128>(t)*ac[j],q);
        }
        iwmc_xof_destroy(xof);
        for(long b=0;b<2;b++) NTL::UpdateMap(weights[b],alpha,multipliers[b],modulus);
        for(long col=0;col<slots;col++) {
          __int128 value=0;
          for(long j=0;j<n;j++) value+=static_cast<__int128>(E[col*n+j])*ac[j];
          ew[col]=center128(value,q);
        }
        for(long channel=0;channel<2;channel++) {
          std::vector<std::int64_t> coefficients(core_count,0);
          for(long j=0;j<n;j++) {
            coefficients[3*c*n+j]=center128(NTL::rep(weights[channel][j]),q);
            coefficients[(3*c+(channel==0?1:2))*n+j]=errorw[j];
          }
          if(channel==0) for(long col=0;col<slots;col++) {
            coefficients[3*crypts*n+col]=ew[col];
            coefficients[3*crypts*n+slots+col]=crypts==1?-ew[col]:(c==0?ew[col]:0);
          }
          __int128 constant=0;
          for(long j=0;j<n;j++) constant+=static_cast<__int128>(ac[j])*NTL::rem(NTL::coeff(cts[c][channel],j),q);
          write64(output,q); write64(output,center128(constant,q));
          output.write(reinterpret_cast<const char*>(coefficients.data()),coefficients.size()*sizeof(coefficients[0]));
          ++row;
        }
      }
      ++prime_number;
    }
    require(row==rows&&output.good(),"projection output incomplete");
    std::cout<<"PASS projection rows="<<rows<<" core_coefficients="<<core_count
             <<" public_inputs_only=1\n";
  } catch(const std::exception& error) { std::cerr<<"ERROR "<<error.what()<<'\n'; return 1; }
}
