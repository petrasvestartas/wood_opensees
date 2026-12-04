"""Independent check of the C++ tutorials with the official OpenSeesPy build.

The C++ tutorials compile OpenSees from source ourselves. A mistake in that
build (wrong file, wrong flag, a stub that is accidentally called) could in
principle change the numbers. This script builds the *same* three models with
OpenSeesPy, the official pre-compiled OpenSees for Python, and checks them
against the *same* hand calculations. If both agree with the hand calculation
to ~1e-9, they agree with each other.

    pip install openseespy
    python verification/check_with_openseespy.py

Units: m, N, Pa. Global Z is up.
"""

import math
import sys

import openseespy.opensees as ops

# Timber grades (same values as src/wood/timber.h)
C24 = dict(name="C24", E=11000e6, G=690e6)
GL24h = dict(name="GL24h", E=11500e6, G=650e6)


def rect(b, h):
    """Section properties, same formulas as src/wood/section.h."""
    t, w = min(b, h), max(b, h)
    r = t / w
    return dict(
        A=b * h,
        Iy=b * h**3 / 12,  # strong axis (depth h along local z)
        Iz=h * b**3 / 12,
        J=w * t**3 / 3 * (1 - 0.63 * r + 0.0525 * r**5),
        Av=5 / 6 * b * h,
    )


failures = 0


def check(what, value, expected, rel=1e-6, abs_tol=1e-9):
    global failures
    ok = abs(value - expected) <= rel * abs(expected) + abs_tol
    failures += 0 if ok else 1
    print(f"  {what:<40} {value:16.6g} {expected:16.6g}  {'ok' if ok else '<-- MISMATCH'}")


def new_model():
    ops.wipe()
    ops.model("basic", "-ndm", 3, "-ndf", 6)
    ops.geomTransf("Linear", 1, 0.0, 0.0, 1.0)  # vecxz = global Z
    ops.timeSeries("Linear", 1)
    ops.pattern("Plain", 1, 1)


def beam(tag, i, j, mat, sec, timoshenko=False):
    if timoshenko:
        # A *different* element from the one the C++ code uses
        # (ElasticTimoshenkoBeam3d instead of ElasticBeam3d with shear areas),
        # so this is an independent implementation of Timoshenko theory.
        ops.element("ElasticTimoshenkoBeam", tag, i, j, mat["E"], mat["G"], sec["A"], sec["J"],
                    sec["Iy"], sec["Iz"], sec["Av"], sec["Av"], 1)
    else:
        ops.element("elasticBeamColumn", tag, i, j, sec["A"], mat["E"], mat["G"], sec["J"],
                    sec["Iy"], sec["Iz"], 1)


def run():
    ops.system("ProfileSPD")
    ops.numberer("Plain")
    ops.constraints("Plain")
    ops.algorithm("Linear")
    ops.integrator("LoadControl", 1.0)
    ops.analysis("Static")
    assert ops.analyze(1) == 0
    ops.reactions()


# -----------------------------------------------------------------------------
print("\nTutorial 01: cantilever, C24 100 x 200, L = 3 m, P = 1 kN")
L, P, s = 3.0, 1000.0, rect(0.100, 0.200)
EI = C24["E"] * s["Iy"]
new_model()
ops.node(1, 0, 0, 0)
ops.node(2, L, 0, 0)
ops.fix(1, 1, 1, 1, 1, 1, 1)
beam(1, 1, 2, C24, s)
ops.load(2, 0, 0, -P, 0, 0, 0)
run()
check("tip deflection uz [mm]", ops.nodeDisp(2, 3) * 1e3, -P * L**3 / (3 * EI) * 1e3)
check("tip rotation ry [mrad]", ops.nodeDisp(2, 5) * 1e3, P * L**2 / (2 * EI) * 1e3)
check("reaction Fz [kN]", ops.nodeReaction(1, 3) / 1e3, P / 1e3)
check("reaction My [kNm]", ops.nodeReaction(1, 5) / 1e3, -P * L / 1e3)
check("element moment My at wall [kNm]", ops.eleResponse(1, "localForce")[4] / 1e3, -P * L / 1e3)

# -----------------------------------------------------------------------------
print("\nTutorial 02: simply supported, GL24h 140 x 400, L = 6 m, w = 5 kN/m")
L, w, s = 6.0, 5000.0, rect(0.140, 0.400)
EI = GL24h["E"] * s["Iy"]
for n in (2, 4, 10):
    new_model()
    for i in range(n + 1):
        ops.node(i + 1, L * i / n, 0, 0)
    ops.fix(1, 1, 1, 1, 1, 0, 0)
    ops.fix(n + 1, 0, 1, 1, 1, 0, 0)
    for e in range(1, n + 1):
        beam(e, e, e + 1, GL24h, s)
        ops.eleLoad("-ele", e, "-type", "-beamUniform", 0.0, -w, 0.0)
    run()
    mid = n // 2 + 1
    exact = lambda x: -w * x * (L**3 - 2 * L * x**2 + x**3) / (24 * EI)
    err = max(abs(ops.nodeDisp(i + 1, 3) - exact(L * i / n)) for i in range(n + 1))
    check(f"midspan uz [mm] ({n} el.)", ops.nodeDisp(mid, 3) * 1e3, -5 * w * L**4 / (384 * EI) * 1e3)
    check("max |uz - exact| over nodes [mm]", err * 1e3, 0.0)
    check("end rotation ry at pin [mrad]", ops.nodeDisp(1, 5) * 1e3, w * L**3 / (24 * EI) * 1e3)
    check("reaction Fz at pin [kN]", ops.nodeReaction(1, 3) / 1e3, w * L / 2 / 1e3)
    check("midspan moment My [kNm]", ops.eleResponse(mid - 1, "localForce")[10] / 1e3, -w * L**2 / 8 / 1e3)

# -----------------------------------------------------------------------------
print("\nTutorial 03: shear deformation, GL24h 140 x 400 cantilever, P = 10 kN")
P, s = 10000.0, rect(0.140, 0.400)
E, G = GL24h["E"], GL24h["G"]
for ratio in (2, 5, 10, 20):
    L = ratio * 0.400
    d_bend = P * L**3 / (3 * E * s["Iy"])
    d_shear = P * L / (G * s["Av"])
    for timo in (False, True):
        new_model()
        ops.node(1, 0, 0, 0)
        ops.node(2, L, 0, 0)
        ops.fix(1, 1, 1, 1, 1, 1, 1)
        beam(1, 1, 2, GL24h, s, timoshenko=timo)
        ops.load(2, 0, 0, -P, 0, 0, 0)
        run()
        name = "Timoshenko" if timo else "Euler-Bernoulli"
        expected = d_bend + d_shear if timo else d_bend
        check(f"L/h={ratio:<4} {name} [mm]", -ops.nodeDisp(2, 3) * 1e3, expected * 1e3)

ops.wipe()
print("\nall OpenSeesPy checks passed" if failures == 0 else f"\n{failures} OpenSeesPy checks FAILED")
sys.exit(0 if failures == 0 else 1)
