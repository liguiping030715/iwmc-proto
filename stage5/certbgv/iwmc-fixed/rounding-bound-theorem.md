# Rounding bound

`Ctxt::modDownToSet` computes `delta` for each current ciphertext part and uses a numerical embedding routine (`Ctxt.cpp:465–533`). The candidate two-part formula cannot be applied unconditionally: tensor-product/relinearization transitions have different part sets. A universal recurrence consequently requires an explicit fixed sequence of those calls and a certified integer/interval replacement for their floating embedding computation. Neither is available in the stock route.
