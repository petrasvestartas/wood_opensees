# 02 · Simply supported floor beam with a uniform load

A glulam beam spanning between two walls, carrying a floor. The most common timber member there
is.

```
             w = 5 kN/m (downwards, whole span)
     | | | | | | | | | | | | | | | | | | | |
     v v v v v v v v v v v v v v v v v v v v
     o===================o===================o----> x
     ^                  mid                  ^
   pin                                    roller
     <--------------- L = 6 m --------------->
```

- Timber: **GL24h** glulam, E = 11 500 MPa
- Section: **140 mm wide × 400 mm deep**
- Span: **L = 6 m**
- Load: **w = 5 kN/m** (e.g. a 2.5 kN/m² floor load on beams spaced 2 m apart)

Code: [`main.cpp`](main.cpp). From here on we use `wood::Model`
([`src/wood/model.h`](../../src/wood/model.h)), a thin wrapper that creates the same OpenSees
objects you met in tutorial 01.

## 1. The theory, in plain words

**Reactions.** The load in total is `w L = 30 kN`. By symmetry each support carries half:

```
R = w L / 2 = 15 kN
```

**Bending moment.** Cut the beam at `x` and look at the left piece: the support pushes up with
`R` at lever arm `x`, the load on that piece (`w x`) pushes down at lever arm `x/2`:

```
M(x) = R x - w x² / 2 = w x (L - x) / 2       largest at midspan: M = w L² / 8 = 22.5 kNm
```

The beam sags, so the bottom is stretched (tension) and the top is squeezed (compression). That
is called a **sagging** moment.

**Deflection.** Integrating the curvature `M(x) / EI` twice, with zero deflection at both
supports, gives the whole deflection curve:

```
uz(x) = - w x (L³ - 2 L x² + x³) / (24 E I)

midspan   δ = 5 w L⁴ / (384 E I)
end slope θ = w L³ / (24 E I)
```

With `I = 0.140 × 0.400³ / 12 = 7.467e-4 m⁴` and `EI = 8.587e6 N·m²`:
`δ = 9.83 mm` and `θ = 5.24 mrad`.

**Is that a lot?** A common limit for floor beams is `L/300` = 20 mm. This beam deflects
`L/611`. The bending stress `M/W = 22 500 / 3.733e-3 = 6.0 MPa` is well below GL24h's 24 MPa.

## 2. Supports in 3D

On paper a "simply supported" beam has a pin at one end and a roller at the other. In 3D we must
stop every way the beam could move as a rigid body, otherwise `K u = F` has no unique solution:

| | ux | uy | uz | rx | ry | rz |
|---|:-:|:-:|:-:|:-:|:-:|:-:|
| pin (left) | held | held | held | held | free | free |
| roller (right) | free | held | held | held | free | free |

- `uz` held at both ends: the walls carry the beam.
- `ux` held at one end only: the beam cannot slide away, but can still expand or shrink freely.
- `uy` held at both ends: the beam cannot swing sideways.
- `rx` held at both ends: the beam cannot roll over about its own axis. Timber engineers call
  this a **fork support** (think of the beam sitting in a steel hanger).
- `ry` free at both ends: the beam ends can rotate as it sags. That is what "simply supported"
  means. Holding `ry` would make the ends clamped and the beam 5 times stiffer.

## 3. Meshes: why the answer does not change

The program solves the beam with **2, 4 and 10 elements** and compares *every node* with the
exact curve `uz(x)`. The error is zero (to rounding) for every mesh.

That is special to straight elastic beam elements: their stiffness matrix and their
"equivalent nodal loads" for a uniform load come from the exact solution of the beam equation,
so the nodes land exactly on the true curve. You only need more elements to *see* the curve at
more points, or for results between nodes. For plates, shells and nonlinear materials this is
no longer true and the mesh matters; we will see that later.

## 4. The sign of the bending moment

The program reads the moment at midspan as the end moment at node j of the element just left of
midspan, and OpenSees reports it as `My = -22.5 kNm`. Why negative for a sagging beam?

OpenSees gives the forces acting *on* the element at its end j, which is the internal force on
a cut face whose outward normal points along +x. The moment of the bending stresses σ about
the local y axis is `My = ∫ z σ dA`. In a sagging beam the bottom (z < 0) is in tension
(σ > 0) and the top (z > 0) in compression (σ < 0), so every part of the integral is negative.

Rule to remember, for horizontal beams with `vecxz = Z` in this project: **sagging = negative
`My` at end j**. At end i the sign flips (the force on a face pointing along -x), which is why
the wall moment in tutorial 01 was also negative: that beam hogs (top in tension) and it was read
at end i.

## 5. Run it

```bash
cmake --build build --target 02_simply_supported
./build/02_simply_supported
```

You will see 18 checks pass: for each mesh, the midspan deflection, the largest error over all
nodes, the end rotation, both reactions and the midspan moment.

## 6. Exercises

1. Use an odd number of elements, e.g. 5. There is no node at midspan any more. Which node
   deflects most, and does it still match `uz(x)`?
2. Replace the uniform load by a point load `P` at midspan (`add_nodal_load`). Check against
   `δ = P L³ / (48 E I)` and `M = P L / 4`.
3. Hold `ry` at both ends as well (clamped ends). Check against `δ = w L⁴ / (384 E I)`, 5 times
   less.
4. Find the smallest GL24h depth (in 40 mm steps) that still meets `L/300`.

Next: [tutorial 03, shear deformation](../03_shear_deformation/README.md).
