#include "iwmc_he_core.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <helib/EncryptedArray.h>
#include <NTL/BasicThreadPool.h>
using namespace iwmc;
double clock_ms(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int argc,char** argv){try{
 NTL::SetNumThreads(1);bool a=argc>1&&std::string(argv[1])=="A";
 std::vector<long>w(a?64:10,a?3:4);if(a)std::fill_n(w.begin(),8,4);
 TaskConfig task(14,a?146:73,a?9:3,a?10:4,a?100:20,w);
 auto context=build_context(a?65535:21845,task.r0,a?494:300,a?3:6);
 require(context.securityLevel()>=128,"paired context below target security estimate");
 auto binary=helib::ContextBuilder<helib::BGV>().m(context.getM()).p(2).r(1).buildModChain(false).build();
 helib::SecKey key(context);key.GenSecKey(0,2);helib::PubKey pub=key;
 const auto& ea=context.getEA();auto observe=[](std::string_view,const helib::Ctxt&){};
 std::cout<<std::fixed<<std::setprecision(6);
 std::cout<<"{\"params\":true,\"profile\":\""<<(a?"A":"B")<<"\",\"security_estimate\":"<<context.securityLevel()<<",\"Q_bits\":"<<context.logOfProduct(context.getCtxtPrimes())/std::log(2.0)<<",\"slots\":"<<ea.size()<<"}"<<std::endl;
 for(int rep=0;rep<4;++rep){auto labels=random_labels(task,ea.size(),20261123+rep);auto truth=eval_plaintext(task,labels,ea.size());
  for(int order=0;order<2;++order){bool dual=(order+rep)%2;
   std::vector<helib::Ctxt> first,second;double enc_start=clock_ms();
   for(long i=0;i<task.K;++i){first.emplace_back(pub);if(!dual){ea.encrypt(first.back(),pub,encode_labels(labels[i],modulus(task.r0)));}
    else {std::vector<long>v(ea.size()),h(ea.size());for(long s=0;s<ea.size();++s){v[s]=labels[i][s]!=0;h[s]=labels[i][s]==1;}
     ea.encrypt(first.back(),pub,v);second.emplace_back(pub);ea.encrypt(second.back(),pub,h);}}
   double enc_ms=clock_ms()-enc_start;size_t bytes=0;for(auto* inputs:{&first,&second})for(const auto& c:*inputs){std::ostringstream os(std::ios::binary);c.writeTo(os);bytes+=os.str().size();}
   double start=clock_ms();helib::Ctxt V(pub),score(pub);
   if(!dual){auto totals=weighted_totals(task,first,observe,true);V=totals.V;score=proportional_numerator(task,totals);finish_proportion(task,score);}
   else {helib::Ctxt H(pub);for(long i=0;i<task.K;++i){auto v=first[i],h=second[i];v.multByConstant(NTL::ZZ(w[i]));h.multByConstant(NTL::ZZ(w[i]));V+=v;H+=h;}
    score=H;score.multByConstant(NTL::ZZ(task.b));auto v=V;v.multByConstant(NTL::ZZ(-task.a));score+=v;score.reducePtxtSpace(modulus(task.r));}
   double agg_ms=clock_ms()-start;align_thresholds(task,score,V);
   auto is=extract_msb(score,task.r,true),iv=extract_msb(V,task.r_V,true);auto out=bit_and(std::move(is),iv);
   double server_ms=clock_ms()-start;
   NTL::ZZX plain;key.Decrypt(plain,out);std::vector<long>decoded;binary.getEA().decode(decoded,plain);
   long correct=0;for(long s=0;s<ea.size();++s)correct+=(decoded[s]&1)==truth[s].I;
   require(correct==ea.size(),"paired dual/single plaintext mismatch");
   std::cout<<"{\"profile\":\""<<(a?"A":"B")<<"\",\"dual\":"<<(dual?"true":"false")<<",\"rep\":"<<rep<<",\"warmup\":"<<(rep==0?"true":"false")<<",\"M\":"<<task.M<<",\"K\":"<<task.K<<",\"input_ciphertexts\":"<<(dual?2:1)*task.K<<",\"input_bytes\":"<<bytes<<",\"encode_encrypt_ms\":"<<enc_ms<<",\"aggregate_score_ms\":"<<agg_ms<<",\"server_ms\":"<<server_ms<<",\"final_capacity\":"<<out.bitCapacity()<<",\"correct\":"<<correct<<",\"of\":"<<ea.size()<<",\"ct_ct_mults\":"<<(dual?0:task.K)+msb_square_count(task.r,true)+msb_square_count(task.r_V,true)+1<<"}"<<std::endl;
  }}return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
