#include <helib/helib.h>
#include <cmath>
#include <iostream>

int main()
{
  helib::Context c=helib::ContextBuilder<helib::BGV>()
                     .m(21845).p(193).r(1).bits(300).c(3).build();
  helib::SecKey sk(c); sk.GenSecKey(); helib::addSome1DMatrices(sk);
  std::cout << "context_primes=" << c.numPrimes() << "\n";
  for(long i=0;i<c.numPrimes();++i)
    std::cout << "prime index=" << i << " value=" << c.ithPrime(i) << "\n";
  std::cout << "ctxt_set=" << c.getCtxtPrimes() << " special_set=" << c.getSpecialPrimes()
            << " digits=" << c.getDigits().size() << " sk_bound=" << sk.getSKeyBound(0) << "\n";
  for(std::size_t i=0;i<c.getDigits().size();++i)
    std::cout << "digit index=" << i << " set=" << c.getDigits()[i]
              << " log2Q=" << c.logOfProduct(c.getDigits()[i])/std::log(2.0) << "\n";
  const auto& ks=sk.keySWlist();
  std::cout << "ks_count=" << ks.size() << "\n";
  for(std::size_t i=0;i<ks.size();++i)
    std::cout << "ks index=" << i << " cols=" << ks[i].NumCols() << " ptxt=" << ks[i].ptxtSpace
              << " log2_noise_heuristic=" << std::log2(NTL::to_double(ks[i].noiseBound))
              << " from_power_s=" << ks[i].fromKey.getPowerOfS()
              << " from_power_x=" << ks[i].fromKey.getPowerOfX() << "\n";
}
