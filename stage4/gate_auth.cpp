// gate_auth.cpp -- Stage 4 / Gate AUTH
//
// The design document proposes
//
//     h_out = H(sid, I*, ct_out)
//
// as evidence that the server evaluated the sanctioned three-state circuit.
// This gate tests the only thing such a hash can actually establish.
//
// Construction:
//   * honest  ct_out = Eval(circuit, ct_in...)      -> verdict bits
//   * forged  ct_out = Enc(pk, raw_label_of_party_j) -> that party's labels
//
// Both are valid ciphertexts under the same pk.  Both admit a self-consistent
// h_out.  A verifier that only recomputes H(sid, I*, ct_out) accepts both,
// while the released verdict differs on most slots.  That is the gap.
//
// Modes:
//   --emit DIR     write honest/forged ciphertexts plus metadata JSON
//   --replay DIR   check that changing sid invalidates a stored h_out
//
// Ciphertexts are written as raw HElib serialisation; the companion Python
// driver (gate_auth.py) hashes them and plays the two verifier roles.

#include "iwmc_he_core.hpp"

#include <NTL/BasicThreadPool.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace iwmc;

namespace {

void write_ct(const helib::Ctxt& ct, const std::string& path)
{
  std::ofstream out(path, std::ios::binary);
  require(out.good(), "cannot open " + path);
  ct.writeTo(out);
}

// Serialise every input ciphertext so the Python driver can build the
// commitment I* = SHA256(in-0 || ... || in-{K-1}).
long write_inputs(const std::vector<helib::Ctxt>& inputs, const std::string& dir)
{
  for (size_t i = 0; i < inputs.size(); ++i)
    write_ct(inputs[i], dir + "/in-" + std::to_string(i) + ".bin");
  return static_cast<long>(inputs.size());
}

struct Args
{
  std::string mode;
  std::string dir;
};

Args parse(int argc, char** argv)
{
  require(argc >= 3, "usage: gate_auth --emit DIR | --replay DIR");
  return {argv[1], argv[2]};
}

} // namespace

int main(int argc, char** argv)
{
  std::cout << std::fixed;
  try {
    NTL::SetNumThreads(1);
    const auto args = parse(argc, argv);

    // Profile B live configuration: K=10, W=40, V_min=20, rho=3/4, d=14, M=146.
    const std::vector<long> weights(10, 4);
    const TaskConfig task(14, 73, 3, 4, 20, weights);
    auto context = build_context(21845, task.r0, 300, 6);
    const auto& ea = context.getEA();

    helib::SecKey key(context);
    key.GenSecKey(0, 2);
    helib::PubKey pub(key);

    auto labels = random_labels(task, ea.size(), 20261123);
    const auto truth = eval_plaintext(task, labels, ea.size());

    std::vector<helib::Ctxt> inputs;
    inputs.reserve(task.K);
    for (const auto& row : labels) {
      helib::Ctxt ct(pub);
      ea.encrypt(ct, pub, encode_labels(row, modulus(task.r0)));
      inputs.push_back(std::move(ct));
    }

    // ---- honest evaluation ------------------------------------------------
    auto observe = [](std::string_view, const helib::Ctxt&) {};
    auto totals = weighted_totals(task, inputs, observe, true);
    auto score = proportional_numerator(task, totals);
    finish_proportion(task, score);
    align_thresholds(task, score, totals.V);
    auto ratio = extract_msb(score, task.r, true);
    auto coverage = extract_msb(totals.V, task.r_V, true);
    auto honest_out = bit_and(std::move(ratio), coverage);

    // ---- forged output: a valid encryption of one party's raw labels ------
    // Party 0 is chosen; its labels are the "selected raw party input".
    helib::Ctxt forged_out(pub);
    ea.encrypt(forged_out, pub, encode_labels(labels[0], modulus(task.r0)));

    // ---- decode both under the secret key, for the record -----------------
    auto decode_bits = [&](const helib::Ctxt& ct) {
      NTL::ZZX plain;
      key.Decrypt(plain, ct);
      const long width = ct.effectiveR();
      const helib::EncryptedArray* use = &ea;
      std::unique_ptr<helib::Context> extra;
      if (width != context.getR()) {
        extra.reset(helib::ContextBuilder<helib::BGV>()
                        .m(context.getM()).p(2).r(width).buildModChain(false).buildPtr());
        use = &extra->getEA();
      }
      std::vector<NTL::ZZX> slots;
      use->decode(slots, plain);
      std::vector<long> bits;
      bits.reserve(slots.size());
      for (const auto& s : slots)
        bits.push_back(NTL::IsZero(s) ? 0 : residue(NTL::conv<long>(NTL::ConstTerm(s)), 2));
      return bits;
    };

    const auto honest_bits = decode_bits(honest_out);
    const auto forged_bits = decode_bits(forged_out);

    long differing = 0;
    for (size_t i = 0; i < honest_bits.size(); ++i)
      if (honest_bits[i] != forged_bits[i])
        ++differing;

    const std::string honest_path = args.dir + "/ct-out-honest.bin";
    const std::string forged_path = args.dir + "/ct-out-forged.bin";
    write_ct(honest_out, honest_path);
    write_ct(forged_out, forged_path);

    const long honest_pass = std::count_if(truth.begin(), truth.end(),
                                           [](const auto& x) { return x.I == 1; });

    std::cout << "{\"gate\":\"AUTH\",\"mode\":\"emit\",\"case\":\"B\","
              << "\"K\":" << task.K << ",\"W\":" << task.W
              << ",\"V_min\":" << task.V_min << ",\"slots\":" << ea.size()
              << ",\"honest_ct\":\"" << honest_path << "\""
              << ",\"forged_ct\":\"" << forged_path << "\""
              << ",\"input_files\":" << write_inputs(inputs, args.dir)
              << ",\"honest_pass_slots\":" << honest_pass
              << ",\"honest_bits_sha_source\":\"" << honest_bits.size() << "\""
              << ",\"forged_source\":\"party0_raw_labels\""
              << ",\"slots_differing\":" << differing
              << ",\"same_verdict\":" << (differing == 0 ? "true" : "false")
              << "}\n";

    // Machine-readable bit vectors for the driver.
    {
      std::ofstream f(args.dir + "/bits.json");
      f << "{\"honest\":[";
      for (size_t i = 0; i < honest_bits.size(); ++i)
        f << (i ? "," : "") << honest_bits[i];
      f << "],\"forged\":[";
      for (size_t i = 0; i < forged_bits.size(); ++i)
        f << (i ? "," : "") << forged_bits[i];
      f << "]}\n";
    }

    return 0;
  } catch (const std::exception& e) {
    std::cerr << "ERROR " << e.what() << "\n";
    return 1;
  }
}
