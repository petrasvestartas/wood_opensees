# wood_opensees

Learn structural analysis of timber structures with [OpenSees](https://github.com/OpenSees/OpenSees), from C++.

OpenSees is a finite element library from UC Berkeley. Most people drive it from Tcl or Python
(and [Alpaca4d](https://alpaca4d.github.io/) drives it from Grasshopper). Here we compile the
part of OpenSees we need straight into a C++ program, so the analysis can live inside our own
timber tools.

The project is also a course. Each tutorial is one small structure, explained in plain words,
solved by OpenSees, and **checked against a hand calculation**. Every tutorial is also a test:
it exits with an error if OpenSees and the hand calculation disagree.

## Tutorials

| # | Structure | What you learn |
|---|-----------|----------------|
| [00](docs/00_concepts.md) | (reading only) | Nodes, degrees of freedom, stiffness, units, axes, how OpenSees is organised |
| [01](tutorials/01_cantilever/README.md) | C24 cantilever, point load | Building a model with the raw OpenSees classes, step by step |
| [02](tutorials/02_simply_supported/README.md) | GL24h floor beam, uniform load | Supports in 3D, distributed loads, meshes, bending moment signs |
| [03](tutorials/03_shear_deformation/README.md) | GL24h cantilevers, short to long | Why timber needs shear deformation (Timoshenko beams) |

Planned next: portal frame, timber floor grid, buckling of a column, natural frequency of a
floor, then plates and shells (CLT panels).

## Build and run

You need CMake 3.20 or newer and a C++17 compiler (GCC, Clang, or Visual Studio 2022).
The first configure downloads a fixed commit of the OpenSees source code once (a large download;
only about 80 of its files are compiled).

```bash
cmake -S . -B build
cmake --build build --config Release -j
ctest --test-dir build -C Release --output-on-failure   # runs every tutorial as a test
./build/01_cantilever                                    # or build\Release\01_cantilever.exe
```

If you already have an OpenSees checkout, skip the download:

```bash
cmake -S . -B build -DFETCHCONTENT_SOURCE_DIR_OPENSEES=/path/to/OpenSees
```

LAPACK is used if CMake finds it (Linux, macOS). Otherwise, for example on Windows, a small
built-in replacement is compiled instead (`src/opensees_glue/lapack_fallback.cpp`, with its own
test).

## How the results are checked

Three independent checks, so that one mistake cannot hide another:

1. **Hand calculation.** Each tutorial compares OpenSees with the closed-form textbook
   formula, to a relative tolerance of 1e-6. In practice they agree to about 1e-15.
2. **Official OpenSeesPy.** [`verification/check_with_openseespy.py`](verification/check_with_openseespy.py)
   builds the same models with the official, pre-compiled OpenSees for Python and checks them
   against the same formulas. For the shear-deformation tutorial it even uses a different element
   (`ElasticTimoshenkoBeam`), so it is a second implementation of the theory.
3. **The formulas themselves.** [`verification/check_formulas.py`](verification/check_formulas.py)
   re-derives every formula numerically with the unit-load method (virtual work), using only
   the bending moment and shear force diagrams. This catches a mistyped formula.

```bash
pip install openseespy
python verification/check_formulas.py
python verification/check_with_openseespy.py
```

Continuous integration runs all of this on Linux, macOS and Windows for every pull request.

## Project layout

```
CMakeLists.txt                  build: downloads OpenSees, builds opensees_core + wood + tutorials
cmake/opensees_sources.cmake    the ~80 OpenSees source files we compile (generated)
src/opensees_glue/              stand-ins for the Tcl/Python interpreter, LAPACK fallback
src/wood/timber.h               timber grades: C24 (EN 338), GL24h (EN 14080)
src/wood/section.h              rectangular section: A, I, W, J, shear area
src/wood/model.h/.cpp           small wrapper around the OpenSees classes
src/wood/check.h                prints "OpenSees vs hand calculation" tables
tutorials/NN_name/              main.cpp + README.md per tutorial
verification/                   independent checks (Python)
tools/find_opensees_sources.py  regenerates cmake/opensees_sources.cmake
```

## Using a new OpenSees class

Only the OpenSees files we use are compiled. When you want a new element, material or solver:

1. Use it in `tools/probe.cpp`.
2. Run `python tools/find_opensees_sources.py --opensees /path/to/OpenSees` (Linux or macOS).
   It follows the linker errors and rewrites `cmake/opensees_sources.cmake`.
3. If it reports an interpreter function it cannot find, add a stub to
   `src/opensees_glue/opensees_glue.cpp`.

## Units

SI everywhere: metres, newtons, pascals (N/m²). So 11 000 MPa is written `11000e6`, a load of
5 kN/m is `5000.0`, and a deflection of `0.0123` means 12.3 mm.
