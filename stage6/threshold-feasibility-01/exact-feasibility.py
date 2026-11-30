#!/usr/bin/env python3
import hashlib,json,math,subprocess
from pathlib import Path
R=Path(__file__).resolve().parent
Q=4596852585800067356049569657199862860600636866561
A=23358512594556443285302630024956401
B=766142097633321200829000386423358507470081188025
N=16384
PARTIES=10
def ceildiv(x,y): return (x+y-1)//y
def bits(x): return math.log2(x) if x>0 else None
def row(lam,sessions,delta_l1=1):
    loss=(sessions-1).bit_length()
    target=lam+loss
    lower=ceildiv((1<<target)*delta_l1-1,2)
    upper=B//PARTIES
    cap=(2*upper+1)//(1<<target)
    return {"lambda_stat":lam,"sessions":sessions,"union_bound_bits":loss,
            "required_effective_lambda":target,"delta_l1_assumed":str(delta_l1),
            "per_share_B_min":str(lower),"per_share_B_max_correctness":str(upper),
            "maximum_delta_l1_at_Bmax":str(cap),
            "maximum_delta_linf_at_Bmax":str(cap//N),
            "nonempty":lower<=upper}
def main():
    assert B==(Q-6*A)//6 and 6*A<Q
    cases=[row(l,s) for l in (40,64,80) for s in (1,10,100,1000000)]
    baseline={
      "Q_out":str(Q),"A_out":str(A),"B_extra":str(B),
      "ordinary_condition":"3*(A_out+B_additional)<Q_out/2",
      "mask_correctness_model":"sum of at most n independent share masks is bounded by n*B_sm",
      "party_count_for_numerics":PARTIES,"ring_dimension":N,
      "per_share_mask_upper_bound":str(B//PARTIES),
      "per_share_mask_upper_bound_log2":bits(B//PARTIES),
      "statistical_model":"independent coefficientwise uniform integer masks on [-B_sm,B_sm]",
      "tv_exact":"1-product_j max(0,1-|delta_j|/(2*B_sm+1))",
      "tv_l1_upper":"min(1, ||delta||_1/(2*B_sm+1))",
      "tv_linf_upper":"min(1, N*||delta||_infinity/(2*B_sm+1))",
      "parameter_rows":cases,
      "interpretation":"Rows prove only a conditional numerical interval for a declared L1 sensitivity bound. They do not identify the protocol-dependent secret shift."
    }
    (R/"feasibility-results.json").write_text(json.dumps(baseline,indent=2,sort_keys=True)+"\n")
    manifest={}
    for h in ("9e159b75e9c3e80ec2750096cbc503e7d19bc734","0f6b715","4faba8b6e5ecbe5a875185aae3a85cf07f44e3cf","6be4316"):
      manifest[h]=subprocess.check_output(["git","rev-parse",h],text=True).strip()
    paths=["stage5/certbgv-kernel-04/independent-numeric-certificate.json","stage5/certbgv-kernel-04/stage6-arithmetic-interface.md","stage5/generalized-depth-optimality-01/VERDICT.md"]
    base=Path(__file__).resolve().parents[2]
    hashes={p:hashlib.sha256((base/p).read_bytes()).hexdigest() for p in paths}
    (R/"freeze-manifest.json").write_text(json.dumps({"commits":manifest,"file_sha256":hashes,"protected_untracked_paths":["stage5/published-baselines-02/source/persistent-base.cpp","stage5/published-baselines-02/source/persistent-benchmark-harness.cpp"]},indent=2,sort_keys=True)+"\n")
    print(json.dumps({"B_extra_log2":bits(B),"B_share_log2":bits(B//PARTIES),"rows":len(cases)},sort_keys=True))
if __name__=="__main__": main()
