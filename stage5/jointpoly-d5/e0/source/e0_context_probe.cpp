#include <helib/helib.h>
#include <cmath>
#include <iostream>

int main()
{
  constexpr long m = 21845;
  constexpr long p = 193;
  constexpr long r = 1;
  // This is a discovery context only.  It deliberately does not assert that
  // the Group-B binary chain is transferable to p=193.
  helib::Context context = helib::ContextBuilder<helib::BGV>()
                               .m(m)
                               .p(p)
                               .r(r)
                               .bits(300)
                               .c(3)
                               .build();
  helib::SecKey secretKey(context);
  secretKey.GenSecKey();
  helib::addSome1DMatrices(secretKey);

  const auto& ctxtPrimes = context.getCtxtPrimes();
  const auto& specialPrimes = context.getSpecialPrimes();
  std::cout << "m=" << context.getM() << " phi_m=" << context.getPhiM()
            << " p=" << context.getP() << " r=" << context.getR()
            << " slots=" << context.getEA().size()
            << " security_level=" << context.securityLevel()
            << " ctxt_prime_count=" << ctxtPrimes.card()
            << " special_prime_count=" << specialPrimes.card()
            << " log2_Q_ctxt=" << context.logOfProduct(ctxtPrimes) / std::log(2.0)
            << " log2_Q_special=" << context.logOfProduct(specialPrimes) / std::log(2.0)
            << " ks_matrices=" << secretKey.keySWlist().size() << "\n";
}
