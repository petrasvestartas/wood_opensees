"""Check the hand-calculation formulas themselves, without OpenSees.

The tutorials compare OpenSees with closed-form formulas such as
delta = 5 w L^4 / (384 E I). If a formula were mistyped, OpenSees would
"fail" for the wrong reason, or worse, two wrong things could agree.

Here every formula is re-derived numerically with the unit-load method
(principle of virtual work), which only needs the bending moment and shear
force diagrams that you can draw from equilibrium:

    deflection = integral( M m / (E I) ) dx  +  integral( V v / (G Av) ) dx

  M, V : moment and shear from the real load
  m, v : moment and shear from a unit load placed where (and in the direction)
         we want the deflection

The integrals are evaluated with Simpson's rule on a fine grid.

    python verification/check_formulas.py
"""

import sys


def simpson(f, a, b, n=2000):
    """Integrate f from a to b with Simpson's rule (n even)."""
    h = (b - a) / n
    s = f(a) + f(b)
    for k in range(1, n):
        s += (4 if k % 2 else 2) * f(a + k * h)
    return s * h / 3


failures = 0


def check(what, numeric, formula, rel=1e-9):
    global failures
    ok = abs(numeric - formula) <= rel * abs(formula)
    failures += 0 if ok else 1
    print(f"  {what:<45} {numeric:16.9g} {formula:16.9g}  {'ok' if ok else '<-- MISMATCH'}")


# Material and section values (same as the tutorials)
def rect(b, h):
    return dict(A=b * h, I=b * h**3 / 12, Av=5 / 6 * b * h)


print("\nCantilever, tip load P (tutorials 01 and 03)")
E, G = 11000e6, 690e6
s = rect(0.100, 0.200)
L, P = 3.0, 1000.0
EI, GAv = E * s["I"], G * s["Av"]
# Real load: M(x) = P (L - x), V = P.  Unit load at tip: m = (L - x), v = 1.
bend = simpson(lambda x: P * (L - x) * (L - x) / EI, 0, L)
shear = simpson(lambda x: P * 1.0 / GAv, 0, L)
check("tip deflection, bending only", bend, P * L**3 / (3 * EI))
check("tip deflection, shear part", shear, P * L / GAv)
# Unit moment at the tip: m = 1 everywhere.
check("tip rotation", simpson(lambda x: P * (L - x) * 1.0 / EI, 0, L), P * L**2 / (2 * EI))

print("\nSimply supported beam, uniform load w (tutorial 02)")
E = 11500e6
s = rect(0.140, 0.400)
L, w = 6.0, 5000.0
EI = E * s["I"]
M = lambda x: w * x * (L - x) / 2  # sagging moment from equilibrium
# Unit load at midspan: m = x/2 left of the middle, (L - x)/2 right of it.
m_mid = lambda x: x / 2 if x <= L / 2 else (L - x) / 2
# Integrate each half separately so Simpson's rule never straddles the kink.
mid = simpson(lambda x: M(x) * m_mid(x) / EI, 0, L / 2) + simpson(lambda x: M(x) * m_mid(x) / EI, L / 2, L)
check("midspan deflection", mid, 5 * w * L**4 / (384 * EI))
check("midspan moment = max of M(x)", M(L / 2), w * L**2 / 8)
# Unit moment at the left support: m = 1 - x/L.
check("end rotation", simpson(lambda x: M(x) * (1 - x / L) / EI, 0, L), w * L**3 / (24 * EI))
# Deflection at a quarter point against the deflection-curve formula.
a = L / 4
m_q = lambda x: x * (L - a) / L if x <= a else a * (L - x) / L
quarter = simpson(lambda x: M(x) * m_q(x) / EI, 0, a) + simpson(lambda x: M(x) * m_q(x) / EI, a, L)
check("quarter-point deflection", quarter, w * a * (L**3 - 2 * L * a**2 + a**3) / (24 * EI))

print("\nRectangular section shortcut (tutorial 03)")
E, G = 11500e6, 650e6
b, h = 0.140, 0.400
s = rect(b, h)
for ratio in (2, 5, 10, 20):
    L = ratio * h
    d_b = L**3 / (3 * E * s["I"])
    d_s = L / (G * s["Av"])
    check(f"shear/bending ratio, L/h = {ratio}", d_s / d_b, 0.3 * (E / G) / ratio**2)

print("\nall formula checks passed" if failures == 0 else f"\n{failures} formula checks FAILED")
sys.exit(0 if failures == 0 else 1)
