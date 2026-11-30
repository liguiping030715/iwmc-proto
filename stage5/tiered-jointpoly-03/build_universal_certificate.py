#!/usr/bin/env python3
"""Exact-integer conservative propagation for the executed Tiered D5-39 code.

This script intentionally charges the maximum public factor-alignment multiplier
(96) after every fixed mod-down.  It is therefore a sound, possibly loose,
certificate generator; the independent verifier recomputes it separately.
"""
import json, math
from pathlib import Path

R = Path(__file__).resolve().parent
P, N, BSK, BERR = 193, 16384, 1 << 12, 1 << 20
par = json.loads((R.parent / "certbgv" / "f1-setup" / "actual-parameter-recovery.json").read_text())
q = {z["index"]: int(z["value"]) for z in par["primes"]}
Q = {l: math.prod(q[i] for i in range(6, l + 1)) for l in range(6, 12)}
PS = q[12] * q[13]
BR = N * P * (1 + BSK) // 2
FRESH = 96 * N + P * (BERR * BERR + BERR + BSK * BERR)
DAG = json.loads((R / "circuit-dag.json").read_text())

def cd(a, b): return (a + b - 1) // b
def cen(c):
    c %= P
    return c if c <= P // 2 else c - P
def bks(l):
    total = 0
    for digit in ((6,7), (8,9), (10,11)):
        v = math.prod(q[i] for i in digit if i <= l)
        if v > 1: total += N * (v - 1) // 2 * BERR
    return cd(P * total, PS)
def node(name, l, a, parts, op, deps):
    return {"name":name,"l":l,"Q":str(Q[l]),"A":str(a),"parts":parts,
            "op":op,"deps":deps,"Q_minus_6A":str(Q[l]-6*a),
            "decrypt_condition":Q[l] > 6*a}
def down(s, l, tag):
    if l == s["l"]: return s
    # Scale-down plus the source-certified two-component rounding bound and
    # maximum public re-alignment. This is deliberately charged rather than
    # silently treating intFactor repair as free.
    a = 96 * (cd(s["a"], Q[s["l"]] // Q[l]) + BR)
    return {"name":tag,"l":l,"a":a,"parts":s["parts"]}
def scalar(s, c, name):
    return {"name":name,"l":s["l"],"a":abs(cen(c))*s["a"],"parts":s["parts"]}
def add(terms, l, name, op="add"):
    ts = [down(t,l,t["name"]+"@"+str(l)) for t in terms]
    return {"name":name,"l":l,"a":sum(t["a"] for t in ts),
            "parts":max(t["parts"] for t in ts),"op":op,"deps":[t["name"] for t in ts]}
def mul(a,b,l,name,lazy=False):
    a,b = down(a,l,a["name"]+"@"+str(l)), down(b,l,b["name"]+"@"+str(l))
    raw=a["a"]*b["a"]
    if lazy: return {"name":name,"l":l,"a":96*raw,"parts":3,"op":"tensor-lazy","deps":[a["name"],b["name"]]}
    return {"name":name,"l":l,"a":96*(raw+bks(l)+BR),"parts":2,"op":"tensor-relin","deps":[a["name"],b["name"]]}
def relin(s,name):
    return {"name":name,"l":s["l"],"a":96*(s["a"]+bks(s["l"])+BR),"parts":2,"op":"relinearize","deps":[s["name"]]}

def aggregate(k, label, lazy, out):
    l = {"name":"L"+label,"l":11,"a":k*FRESH,"parts":2}
    if lazy:
        v = relin({"name":"V"+label+"_threepart","l":11,"a":k*FRESH*FRESH,"parts":3},"V"+label)
    else:
        v = {"name":"V"+label,"l":11,"a":k*96*(FRESH*FRESH+bks(11)+BR),"parts":2}
    out += [node(l["name"],11,l["a"],2,"add-input",["z"]), node(v["name"],11,v["a"],2,"aggregate-relin",["z"])]
    x=scalar(add([v,l],11,"x"+label+"_sum"),97,"x"+label)
    y=scalar(add([v,l],11,"y"+label+"_sum"),97,"y"+label)
    out += [node(x["name"],11,x["a"],2,"count-map",[v["name"],l["name"]]), node(y["name"],11,y["a"],2,"count-map",[v["name"],l["name"]])]
    return x,y

def build(lazy):
    emitted=[]; ax,ay=aggregate(3,"a",lazy,emitted); bx,by=aggregate(7,"b",lazy,emitted)
    state={"ax":ax,"ay":ay,"bx":bx,"by":by,"one":{"name":"one","l":11,"a":1,"parts":2}}
    for n in DAG["nodes"]:
        ident,op,d=n["id"],n["op"],n["depth"]
        if op[0] in ("input","const"): continue
        l=11-d
        if op[0]=="lin":
            terms=[scalar(state[name],coef,ident+"_"+name) for name,coef in op[1]]
            s=add(terms,l,ident,"linear"); state[ident]=s
        else:
            is_last=lazy and ident in {"Z0","Z1","Z2","Z3"}
            state[ident]=mul(state[op[1]],state[op[2]],l,ident,is_last)
        s=state[ident]; emitted.append(node(ident,s["l"],s["a"],s["parts"],s.get("op",op[0]),s.get("deps",op[1:])))
    final=state["out"]
    if lazy: final=relin(final,"out_relin"); emitted.append(node(final["name"],final["l"],final["a"],2,"relinearize",["out"]))
    return emitted,final

for route,lazy in (("eager",False),("lazy",True)):
    nodes,final=build(lazy)
    status="PROVED-CONDITIONAL" if all(n["decrypt_condition"] for n in nodes) else "VACUOUS"
    cert={"status":status,"criterion":"6*A<Q","route":route,"setup_assumptions":{"B_sk":BSK,"B_error":BERR,"fresh_phase":FRESH},"nodes":nodes,"Q_out":str(Q[final["l"]]),"A_out":str(final["a"]),"B_extra_floor":str(Q[final["l"]]//6-final["a"]),"minimum":min(nodes,key=lambda n:int(n["Q_minus_6A"]))}
    (R/(route+"-universal-certificate.json")).write_text(json.dumps(cert,indent=2)+"\n")
