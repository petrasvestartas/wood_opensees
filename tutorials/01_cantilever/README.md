# 01 · Cantilever with a point load

The simplest structure there is: a beam built into a wall at one end, free at the other, with a
weight hanging from the tip. Think of a timber balcony joist, or a shelf bracket.

```
     z
     ^      P = 1 kN
     |      |
|####|      v
|####o=================o----> x
|####  node 1       node 2
wall    <---- L = 3 m --->
```

- Timber: **C24** solid softwood, E = 11 000 MPa, G = 690 MPa
- Section: **100 mm wide × 200 mm deep**, depth vertical
- Span: **L = 3 m**
- Load: **P = 1 kN** downwards at the tip (about a 100 kg mass)

Code: [`main.cpp`](main.cpp). It uses the raw OpenSees classes on purpose, so you see every
object once. Read it from top to bottom alongside this page.

## 1. The theory, in plain words

**Equilibrium first.** Nothing moves overall, so the wall must push up with exactly `P` and must
also stop the beam from rotating. The load `P` acts at a lever arm `L` from the wall, so the wall
has to hold a moment `P·L`.

**Bending moment.** Cut the beam at a distance `x` from the wall and look at the piece to the
right of the cut. Only `P` acts on it, at a lever arm `L - x`. So the bending moment is

```
M(x) = P (L - x)          largest at the wall: M = P L = 1 kN × 3 m = 3 kNm
```

The **shear force** is the same everywhere: `V = P = 1 kN`.

**Stiffness of the section.** How hard it is to bend a rectangle about its strong axis is its
second moment of area

```
I = b h³ / 12 = 0.100 × 0.200³ / 12 = 6.667e-5 m⁴
```

Depth counts with its cube: a beam twice as deep is 8 times stiffer. That is why joists stand
on their edge. Multiply by the material stiffness and you get the bending stiffness
`EI = 11 000e6 × 6.667e-5 = 733 300 N·m²`.

**Deflection.** The beam bends with a curvature of `M(x) / EI` at every point. Adding up that
curvature along the beam, starting from zero slope and zero deflection at the wall, gives the classic results (and `verification/check_formulas.py` re-derives them
numerically):

```
tip deflection   δ = P L³ / (3 E I) = 1000 × 27 / (3 × 733 300) = 0.01227 m = 12.27 mm
tip rotation     θ = P L² / (2 E I) = 1000 × 9  / (2 × 733 300) = 0.00614 rad
```

**Stress.** The largest bending stress, at the top and bottom of the section at the wall, is

```
σ = M / W,   W = b h² / 6 = 6.667e-4 m³,   σ = 3000 / 6.667e-4 = 4.5 MPa
```

C24's characteristic bending strength is 24 MPa, so this beam is far from breaking. (A real
Eurocode 5 check also reduces the strength for load duration and moisture, and adds safety
factors. That comes later.)

## 2. What the program does

1. Creates a `Domain`, two `Node`s, and clamps node 1 with six `SP_Constraint`s.
2. Adds one `ElasticBeam3d` element. Its `LinearCrdTransf3d` with `vecxz = (0, 0, 1)` makes the
   section's local z axis point up, so the 200 mm depth is vertical and `Iy = b h³/12` is the
   stiffness that resists the load.
3. Puts a `NodalLoad` of `Fz = -1000 N` on node 2, inside a `LoadPattern`.
4. Builds a `StaticAnalysis` from its parts and calls `analyze(1)`.
5. Reads the tip displacement, the support reactions and the element's end forces, and compares
   each with the hand calculation.

## 3. Run it

```bash
cmake --build build --target 01_cantilever
./build/01_cantilever
```

```
  quantity                                       OpenSees        hand calc  rel. diff
  --------------------------------------------------------------------------------------
  tip deflection uz [mm]                         -12.2727         -12.2727    1.4e-16  ok
  tip rotation ry [mrad]                          6.13636          6.13636    1.4e-16  ok
  reaction Fz [kN]                                      1                1    2.2e-16  ok
  reaction My [kNm]                                    -3               -3    1.5e-16  ok
  reaction Fx, Fy, Mx, Mz (sum |.|)                     0                0    0.0e+00  ok
  element moment My at wall [kNm]                      -3               -3    1.5e-16  ok
  element moment My at tip [kNm]                        0                0    0.0e+00  ok
  element shear Vz at wall [kN]                         1                1    2.2e-16  ok
  --------------------------------------------------------------------------------------
  all 8 checks passed
```

A relative difference of 1e-16 is the rounding error of a `double`: OpenSees and the formula give
the same number.

## 4. Reading the signs

- `uz` is **negative**: the tip moves down, against +Z.
- `ry` is **positive**: by the right-hand rule a rotation about +Y turns +X towards -Z, which is
  exactly how the tip dips.
- The reaction moment `My` is **negative**. The load creates a moment about the wall of
  `r × F = (L, 0, 0) × (0, 0, -P) = (0, +P L, 0)`; the wall must supply the opposite, `-P L`.
- Element end forces (`localForce`) are the forces acting **on the element** at its two ends,
  in its local axes, in the order `N Vy Vz T My Mz` for node i, then the same for node j. At the
  wall they are equal to the reactions; at the free tip the moment is zero.

## 5. Exercises

Change one number at a time, predict the answer with the formulas, then run.

1. Double the span to 6 m. The deflection grows 8 times (L³). Does the program agree?
2. Turn the section on its side (`RectangularSection(0.200, 0.100)`). Predict the factor.
3. Change `C24()` to `GL24h()`. Only E changes. By how much does the deflection drop?
4. Add the beam's own weight. It is a uniform load `w = ρ g A` = 420 × 9.81 × 0.02 = 82 N/m.
   With wood::Model this is one line, `add_uniform_load(e, 0.0, -w)`; the extra deflection is
   `w L⁴ / (8 E I)`.
5. The program prints the shear deflection it ignores, `P L / (G Av)` = 0.26 mm, about 2 % here.
   Tutorial 03 shows when that is no longer small.

Next: [tutorial 02, a simply supported floor beam](../02_simply_supported/README.md).
