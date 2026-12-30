#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""The kit's written cases as C++, for ArmTest.cpp. arm-from-the-wrist.json is NSWP's, unchanged
(packages/sdk/test, ff6ff57b3)."""
import json, sys

d = json.load(open(sys.argv[1]))
m = d["measures"]
v = lambda a: "{%s}" % ", ".join(repr(float(n)) for n in a)
print("static const double kMeasures[] = %s;" % v([
    m["scale"], m["joint"]["up"], m["joint"]["back"], m["joint"]["thumb"], m["menu"]["along"], m["menu"]["edge"],
    m["menu"]["lift"], m["menu"]["around"], m["menu"]["tip"], m["aside"]["end"], m["aside"]["out"], m["aside"]["over"],
    m["turnOver"]]))
print("static const Case kCases[] = {")
for c in d["cases"]:
    e, w = c["expect"], c["wrist"]
    print("  {%s, %s, %s, %r, %s, %s, %s, %s, %r, %s, %s, %s, %s, %s, %s}," % (
        json.dumps(c["name"]), "true" if c["side"] == "left" else "false", v(c["head"]), float(c["bar"]), v(w["at"]),
        v(w["turn"]), "true" if e["seen"] == "back" else "false", "true" if e["edge"] == "thumb" else "false",
        float(e["aside"]), v(e["wrist"]), v(e["elbow"]), v(e["menu"]["foot"]), v(e["menu"]["right"]),
        v(e["menu"]["up"]), v(e["menu"]["face"])))
print("};")
