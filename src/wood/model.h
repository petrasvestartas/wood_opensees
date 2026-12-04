#pragma once
// model.h - a small, readable wrapper around the OpenSees C++ classes.
//
// Tutorial 01 builds a model with the raw OpenSees objects (Domain, Node,
// ElasticBeam3d, LoadPattern, StaticAnalysis, ...) so you can see every piece.
// Writing all of that for every example quickly gets repetitive, so the later
// tutorials use this class. It does exactly the same thing underneath; read
// model.cpp side by side with tutorial 01 and you will recognise each step.
//
// Conventions
//   * 3D model, 6 degrees of freedom per node: ux uy uz rx ry rz
//   * SI units: m, N, Pa, N/m, N*m
//   * global Z is up (as in Rhino / Grasshopper); gravity acts along -Z
//   * tags (ids) of nodes and elements start at 1, in the order you add them

#include <array>
#include <memory>

#include "section.h"
#include "timber.h"

class Domain;  // OpenSees

namespace wood {

using Vec3 = std::array<double, 3>;
using Dofs6 = std::array<double, 6>;  // ux uy uz rx ry rz  (or Fx Fy Fz Mx My Mz)

// Which boundary conditions to apply at a node. true = this DOF is held at 0.
using Fixity = std::array<bool, 6>;
inline constexpr Fixity FIXED = {true, true, true, true, true, true};      // clamped
inline constexpr Fixity PINNED = {true, true, true, false, false, false};  // translations held
inline constexpr Fixity FREE = {false, false, false, false, false, false};

// Euler-Bernoulli: plane sections stay perpendicular to the beam axis, no
// shear deformation (the usual "engineering beam theory").
// Timoshenko: adds the deflection caused by shear. Matters for timber because
// wood is soft in shear (E/G ~ 16 instead of ~2.6 for steel). See tutorial 03.
enum class BeamTheory { EulerBernoulli, Timoshenko };

// The 12 end forces of a beam element, in the element's LOCAL axes, as forces
// acting ON the element at its two end nodes (OpenSees "localForce" response).
struct BeamEndForces {
    // index 0 = start node (i), 1 = end node (j)
    double N[2];   // axial force     along local x
    double Vy[2];  // shear force     along local y
    double Vz[2];  // shear force     along local z
    double T[2];   // torsion         about local x
    double My[2];  // bending moment  about local y  (strong axis of a section)
    double Mz[2];  // bending moment  about local z  (weak axis of a section)
};

class Model {
public:
    Model();
    ~Model();
    Model(const Model &) = delete;
    Model &operator=(const Model &) = delete;

    // ---- geometry and supports -------------------------------------------
    int add_node(double x, double y, double z);
    void fix(int node, const Fixity &fixity);

    // A straight beam between two nodes, with a rectangular timber section.
    // `vecxz` is any vector in the local x-z plane of the element; it decides
    // how the section is rotated around the beam axis. The default (global Z)
    // makes the section depth h point up for a horizontal beam, so gravity
    // bends the beam about its strong axis.
    int add_beam(int node_i, int node_j, const RectangularSection &section, const Timber &timber,
                 BeamTheory theory = BeamTheory::EulerBernoulli, Vec3 vecxz = {0.0, 0.0, 1.0});

    // ---- loads -----------------------------------------------------------
    // Point force/moment at a node, in GLOBAL axes: Fx Fy Fz [N], Mx My Mz [N*m].
    void add_nodal_load(int node, const Dofs6 &load);

    // Uniformly distributed load on a beam, in the element's LOCAL axes [N/m].
    // For a horizontal beam with the default vecxz, local z = global Z, so a
    // gravity load of w N/m is add_uniform_load(e, 0, -w).
    void add_uniform_load(int element, double wy, double wz, double wx = 0.0);

    // ---- analysis --------------------------------------------------------
    // Linear static analysis: assembles K, solves K u = F. Throws on failure.
    void solve();

    // ---- results (valid after solve) --------------------------------------
    Dofs6 displacement(int node) const;  // ux uy uz [m], rx ry rz [rad], global
    Dofs6 reaction(int node) const;      // support reactions, global [N], [N*m]
    BeamEndForces end_forces(int element) const;

    int num_nodes() const { return num_nodes_; }
    int num_elements() const { return num_elements_; }

    // Direct access to the underlying OpenSees domain for anything else.
    Domain &domain() { return *domain_; }

private:
    std::unique_ptr<Domain> domain_;
    int num_nodes_ = 0;
    int num_elements_ = 0;
    int num_loads_ = 0;
    bool solved_ = false;
};

} // namespace wood
