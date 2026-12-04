# 00 · Concepts you need before tutorial 01

No code in this one. Ten minutes of reading that make the rest much easier.

## 1. What a structural analysis answers

You have a structure (beams, columns, slabs), you know how it is supported and what loads act on
it. You want to know:

- **How much does it move?** (deflections, rotations). Too much and floors feel bouncy, plaster
  cracks, doors jam. This is *serviceability*.
- **What forces flow through it?** (axial force, shear force, bending moment in every member,
  and reactions at the supports). From these you get stresses and compare them with what the
  timber can carry. This is *strength* (ultimate limit state).

A linear elastic analysis, which is what tutorials 01 to 03 do, assumes the material springs
back like a spring and the displacements are small. For timber under normal service loads that
is a good model.

## 2. The finite element idea in one paragraph

Cut the structure into pieces (**elements**) joined at points (**nodes**). For each element we
know exactly how hard it is to push its ends around: that is its **stiffness matrix** `k`. Adding
all element stiffnesses together gives the stiffness `K` of the whole structure. The loads `F`
at the nodes and the unknown displacements `u` of the nodes are related by

```
K u = F
```

Solve that linear system, and you have every node's displacement. From the displacements, each
element computes its internal forces. That is all a linear static analysis does. For straight
elastic beams, the element stiffness comes from the exact solution of the beam equation, so the
answers at the nodes are exact (tutorial 02 shows this).

## 3. Degrees of freedom (DOFs)

A node in 3D can move in 6 independent ways:

| DOF | name | meaning | matching load |
|----:|------|---------|---------------|
| 0 | ux | move along X | force Fx |
| 1 | uy | move along Y | force Fy |
| 2 | uz | move along Z | force Fz |
| 3 | rx | rotate about X | moment Mx |
| 4 | ry | rotate about Y | moment My |
| 5 | rz | rotate about Z | moment Mz |

A **support** holds some DOFs at zero. A clamped end (built into a wall) holds all six. A pin
holds the three translations. A roller holds fewer still. If the supports leave any rigid-body
motion free (the structure could slide or spin without bending), `K` cannot be solved and
the analysis fails. In 3D that is easy to forget; tutorial 02 shows how to support a simple
beam properly.

## 4. Axes and signs

**Global axes:** X and Y horizontal, **Z up**, as in Rhino and Grasshopper. Gravity is `-Z`.

**Rotations** follow the right-hand rule: point your right thumb along the axis, your fingers
curl in the positive direction. A positive rotation about +Y turns +X towards -Z. So a beam
along X that sags downward at its tip has a *positive* `ry` there.

**Local axes of a beam:** `x` runs along the beam from its first node to its second. `y` and
`z` lie in the cross-section. You choose them with a vector called `vecxz` that lies in the
local x-z plane. In this project `vecxz` = global Z by default, so for a horizontal beam local
z points up and local y points sideways. The section depth `h` is measured along local z, so
gravity bends the beam about local y, using the strong-axis second moment `Iy = b h³ / 12`.

```
        local z (up)
          ^
     +----|----+
     |    |    |  h
     |    +----|---> local y
     |         |
     +---------+
          b
```

## 5. Units

Everything is SI base units: **m, N, Pa**. Then every formula works without conversion factors.

| quantity | unit | example |
|----------|------|---------|
| length | m | 200 mm = `0.200` |
| force | N | 1 kN = `1000.0` |
| line load | N/m | 5 kN/m = `5000.0` |
| moment | N·m | 3 kNm = `3000.0` |
| stress, E, G | Pa = N/m² | 11 000 MPa = `11000e6` |
| second moment I | m⁴ | |

## 6. Timber is not steel

Three things make wood different for analysis:

1. **It is anisotropic.** Stiff and strong along the grain, weak across it. A beam uses the
   along-the-grain modulus `E0`. Across the grain `E90` is about 30 times smaller.
2. **It is soft in shear.** `E/G ≈ 16` for timber, but `≈ 2.6` for steel. So beams deflect
   noticeably more than the plain bending formula says, especially short deep ones.
   Tutorial 03 is about this.
3. **Its properties scatter.** Standards give mean values (`E0_mean`) for deflections and
   force distribution, and 5 % values (`E0_05`) for stability checks like buckling.

The grades used here, in [`src/wood/timber.h`](../src/wood/timber.h):

| grade | standard | E0,mean | E0,05 | G,mean | ρk | fm,k |
|-------|----------|--------:|------:|-------:|---:|-----:|
| C24 (solid softwood) | EN 338:2016 | 11 000 MPa | 7 400 MPa | 690 MPa | 350 kg/m³ | 24 MPa |
| GL24h (glulam) | EN 14080:2013 | 11 500 MPa | 9 600 MPa | 650 MPa | 385 kg/m³ | 24 MPa |

## 7. How OpenSees is organised

OpenSees splits the job into many small objects so each part can be replaced on its own. You
will see all of them in tutorial 01:

```
Domain ─── holds the model
 ├─ Node              points with DOFs
 ├─ SP_Constraint     "this DOF is held at a value" (supports)
 ├─ Element           ElasticBeam3d, ... (each knows its stiffness)
 │    └─ CrdTransf    local axes of the element (LinearCrdTransf3d)
 └─ LoadPattern       a group of loads
      ├─ TimeSeries   how the loads are scaled (LinearSeries: factor 1)
      ├─ NodalLoad    point loads on nodes
      └─ ElementalLoad loads on elements (Beam3dUniformLoad)

StaticAnalysis ─── solves the model
 ├─ AnalysisModel     bridge between the Domain and the equations
 ├─ ConstraintHandler PlainHandler: applies the supports
 ├─ DOF_Numberer      PlainNumberer: numbers the unknowns
 ├─ LinearSOE         ProfileSPDLinSOE: stores K and F (and its solver)
 ├─ SolutionAlgorithm Linear: one solve, no iterations
 └─ Integrator        LoadControl: apply 100 % of the loads in one step
```

The words in the Tcl/Python OpenSees manuals map directly onto these classes: `node` → `Node`,
`fix` → `SP_Constraint`, `element elasticBeamColumn` → `ElasticBeam3d`, `system ProfileSPD` →
`ProfileSPDLinSOE`, and so on. So the OpenSees documentation and Alpaca4d examples remain useful
references for the C++ code.

Next: [tutorial 01, a cantilever](../tutorials/01_cantilever/README.md).
