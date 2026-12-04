# 03 · Shear deformation: why timber beams deflect more than the textbook says

Tutorials 01 and 02 used the "engineering beam theory" (Euler-Bernoulli). It assumes the beam
deforms only by bending. For steel that is almost true. For timber, it can be noticeably wrong.

```
     z
     ^      P = 10 kN
     |      |
|####|      v
|####o=================o----> x      the same cantilever, for
|####                                L = 2h, 5h, 10h and 20h
wall    <------ L ------>
```

- Timber: **GL24h**, E = 11 500 MPa, **G = 650 MPa**
- Section: **140 × 400 mm**
- Spans: **L/h = 2, 5, 10, 20** (0.8 m to 8 m)
- Load: **P = 10 kN** at the tip

Code: [`main.cpp`](main.cpp).

## 1. Two ways a beam deforms

Imagine the beam as a stack of thin slices across its length.

- **Bending:** the slices tilt relative to each other, like the pages of a book when you curve
  it. This is resisted by `E I`.
- **Shear:** neighbouring slices slide past each other, like a deck of cards pushed sideways.
  This is resisted by `G Av`, the shear modulus times the *shear area* `Av`. For a rectangle
  `Av = 5/6 · b h`. The 5/6 accounts for the shear stress not being uniform over the depth
  (it is largest at mid-depth and zero at the top and bottom).

The two add up. For a cantilever with a tip load:

```
δ = P L³ / (3 E I)   +   P L / (G Av)
    bending              shear
```

Euler-Bernoulli keeps only the first part. **Timoshenko beam theory** keeps both.

## 2. When does shear matter?

Divide the shear part by the bending part. For a rectangle (`I = b h³/12`, `Av = 5/6 b h`) almost
everything cancels:

```
shear / bending = 3 E I / (G Av L²) = 0.3 · (E / G) · (h / L)²
```

Two things control it:

- **E/G**, a material property. Steel: 2.6. Timber: about 16 to 18 (17.7 for GL24h).
- **h/L**, how stocky the beam is. Bending grows with L³, shear only with L, so shear matters most
  for **short, deep** beams.

For a GL24h beam with L = 10 h, shear adds 5.3 %. A steel beam of the same shape: 0.8 %.

## 3. What the program does

For each span it builds the cantilever twice with `wood::Model`:

- `BeamTheory::EulerBernoulli`: `ElasticBeam3d` without shear areas.
- `BeamTheory::Timoshenko`: `ElasticBeam3d` with `Avy = Avz = 5/6 b h`. OpenSees then adds the
  shear flexibility to the element stiffness.

It checks both against the formulas, and checks the shortcut `0.3 (E/G)(h/L)²` too.
`verification/check_with_openseespy.py` repeats this with a *different* OpenSees element
(`ElasticTimoshenkoBeam`), and `verification/check_formulas.py` derives the shear term with the
unit-load method, so the theory is checked three ways.

## 4. Run it

```bash
cmake --build build --target 03_shear_deformation
./build/03_shear_deformation
```

```
     L/h    L [m]   bending [mm]     shear [mm]    shear share
       2     0.80          0.199          0.264          57.0%
       5     2.00          3.106          0.659          17.5%
      10     4.00         24.845          1.319           5.0%
      20     8.00        198.758          2.637           1.3%
```

For the stubby L = 2h beam, more than half the deflection comes from shear. Euler-Bernoulli would
underestimate it by a factor of 2.3.

## 5. What this means in practice

- Timber deflection checks to Eurocode 5 commonly include shear deformation for this reason.
- Use `BeamTheory::Timoshenko` for timber by default. For long slender members it changes little;
  for short deep ones (lintels, transfer beams, short glulam cantilevers) it matters.
- Shear deformation matters even more for **cross-laminated timber (CLT)** panels, where the
  cross layers are very soft in "rolling shear". We will meet that with plates.

## 6. Exercises

1. Run the simply supported beam of tutorial 02 with `BeamTheory::Timoshenko`. The midspan
   deflection should grow by `w L² / (8 G Av)`. Is that more or less than 5 %?
2. Pretend the beam is steel: set `G = E / 2.6` in a copy of the timber grade. Watch the shear
   share drop.
3. At what L/h does shear add exactly 10 % for GL24h? Solve `0.3 · 17.7 · (h/L)² = 0.1`, then
   check with the program.
