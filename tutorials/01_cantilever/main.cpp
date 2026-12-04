// Tutorial 01 - A timber cantilever with a point load at the tip.
//
// Read README.md in this folder first: it explains the structure, the theory
// and the hand calculation. This file builds the same model in OpenSees with
// the raw OpenSees C++ classes, one step at a time, and then compares the
// results with the hand calculation.
//
//        z
//        ^      P = 1 kN (downwards)
//        |      |
//   |####|      v
//   |####o=================o----> x
//   |####  node 1       node 2
//   wall    <------ L ------>
//
// Units: m, N, Pa.

#include <cmath>
#include <cstdio>

// OpenSees: the model
#include <Domain.h>
#include <ElasticBeam3d.h>
#include <LinearCrdTransf3d.h>
#include <Node.h>
#include <SP_Constraint.h>
// OpenSees: loads
#include <LinearSeries.h>
#include <LoadPattern.h>
#include <NodalLoad.h>
// OpenSees: the analysis
#include <AnalysisModel.h>
#include <Linear.h>
#include <LoadControl.h>
#include <PlainHandler.h>
#include <PlainNumberer.h>
#include <ProfileSPDLinDirectSolver.h>
#include <ProfileSPDLinSOE.h>
#include <StaticAnalysis.h>
// OpenSees: reading element results
#include <DummyStream.h>
#include <Information.h>
#include <Response.h>
#include <Vector.h>

// Our helpers: timber grades, section formulas, result checker
#include <wood/check.h>
#include <wood/section.h>
#include <wood/timber.h>

int main()
{
    // ------------------------------------------------------------------
    // 0. Input data
    // ------------------------------------------------------------------
    const double L = 3.0;      // span [m]
    const double P = 1000.0;   // tip load [N] (= 1 kN, about 100 kg)
    const wood::Timber timber = wood::C24();
    const wood::RectangularSection sec(0.100, 0.200);  // b = 100 mm wide, h = 200 mm deep

    const double E = timber.E0_mean;  // 11 000 MPa
    const double G = timber.G_mean;   //    690 MPa
    std::printf("Tutorial 01: cantilever, %s, %g x %g mm, L = %g m, P = %g kN\n",
                timber.name.c_str(), sec.b * 1e3, sec.h * 1e3, L, P / 1e3);

    // ------------------------------------------------------------------
    // 1. The Domain: the container that holds the whole model.
    // ------------------------------------------------------------------
    Domain *domain = new Domain();

    // ------------------------------------------------------------------
    // 2. Nodes: points in space. Each has 6 degrees of freedom (DOFs):
    //    3 displacements (ux, uy, uz) and 3 rotations (rx, ry, rz).
    //    Node(tag, number of DOFs, x, y, z)
    // ------------------------------------------------------------------
    domain->addNode(new Node(1, 6, 0.0, 0.0, 0.0));  // at the wall
    domain->addNode(new Node(2, 6, L, 0.0, 0.0));    // free tip

    // ------------------------------------------------------------------
    // 3. Supports: the wall clamps node 1, so all 6 DOFs are held at zero.
    //    One SP_Constraint ("single point constraint") per DOF.
    //    DOF numbers: 0=ux 1=uy 2=uz 3=rx 4=ry 5=rz
    // ------------------------------------------------------------------
    for (int dof = 0; dof < 6; ++dof) domain->addSP_Constraint(new SP_Constraint(1, dof, 0.0, true));

    // ------------------------------------------------------------------
    // 4. The element: an elastic beam between node 1 and node 2.
    //
    //    The coordinate transformation tells the element how its section is
    //    oriented. Its local x axis runs from node 1 to node 2. The vector
    //    vecxz (here global Z) lies in the element's local x-z plane, so local
    //    z points up and the 200 mm depth of the section is vertical.
    //    "Linear" = small displacements (first-order analysis).
    // ------------------------------------------------------------------
    Vector vecxz(3);
    vecxz(0) = 0.0;
    vecxz(1) = 0.0;
    vecxz(2) = 1.0;
    LinearCrdTransf3d transf(1, vecxz);

    // ElasticBeam3d(tag, A, E, G, J, Iy, Iz, node i, node j, transformation)
    //   A  area, J torsion constant,
    //   Iy second moment about local y (strong axis here: b h^3/12),
    //   Iz second moment about local z (weak axis: h b^3/12).
    domain->addElement(new ElasticBeam3d(1, sec.A(), E, G, sec.J(), sec.Iy(), sec.Iz(), 1, 2, transf));

    // ------------------------------------------------------------------
    // 5. Loads. OpenSees groups loads in a LoadPattern. The pattern's time
    //    series scales the loads; a LinearSeries with factor 1 means "apply
    //    the loads as given".
    //    The nodal load vector has 6 entries: Fx Fy Fz Mx My Mz (global).
    // ------------------------------------------------------------------
    LoadPattern *pattern = new LoadPattern(1);
    pattern->setTimeSeries(new LinearSeries(1, 1.0));
    domain->addLoadPattern(pattern);

    Vector load(6);
    load(2) = -P;  // Fz = -1000 N, pointing down
    domain->addNodalLoad(new NodalLoad(1, 2, load), 1);

    // ------------------------------------------------------------------
    // 6. The analysis. OpenSees splits "solve K u = F" into small objects
    //    so that each part can be swapped independently:
    //      AnalysisModel   connects the domain to the equations
    //      PlainHandler    enforces the supports by removing fixed DOFs
    //      PlainNumberer   gives each free DOF an equation number
    //      ProfileSPD...   stores K (symmetric, positive definite) and solves it
    //      Linear          algorithm: assemble and solve once (no iterations)
    //      LoadControl     integrator: apply load factor 1.0 in 1 step
    // ------------------------------------------------------------------
    AnalysisModel *model = new AnalysisModel();
    PlainHandler *handler = new PlainHandler();
    PlainNumberer *numberer = new PlainNumberer();
    ProfileSPDLinDirectSolver *solver = new ProfileSPDLinDirectSolver();
    ProfileSPDLinSOE *soe = new ProfileSPDLinSOE(*solver);
    Linear *algorithm = new Linear();
    LoadControl *integrator = new LoadControl(1.0, 1, 1.0, 1.0);

    StaticAnalysis analysis(*domain, *handler, *numberer, *model, *algorithm, *soe, *integrator);
    if (analysis.analyze(1) != 0) {
        std::printf("analysis failed\n");
        return 1;
    }

    // ------------------------------------------------------------------
    // 7. Results
    // ------------------------------------------------------------------
    // 7a. Displacement of the tip (node 2): ux uy uz rx ry rz
    const Vector &u = domain->getNode(2)->getDisp();
    const double uz_tip = u(2);  // [m]
    const double ry_tip = u(4);  // [rad]

    // 7b. Support reactions (node 1): Fx Fy Fz Mx My Mz
    domain->calculateNodalReactions(0);
    const Vector &R = domain->getNode(1)->getReaction();

    // 7c. Internal forces of the element, in its local axes, as forces acting
    //     ON the element at node i (first 6) and node j (last 6):
    //     N Vy Vz T My Mz | N Vy Vz T My Mz
    DummyStream quiet;
    const char *what[1] = {"localForce"};
    Response *response = domain->getElement(1)->setResponse(what, 1, quiet);
    response->getResponse();
    const Vector f = response->getInformation().getData();
    delete response;
    const double My_support = f(4);  // bending moment at node 1, about local y

    // ------------------------------------------------------------------
    // 8. Hand calculation (see README.md for the derivation)
    // ------------------------------------------------------------------
    const double I = sec.Iy();                         // strong axis
    const double delta = P * L * L * L / (3 * E * I);  // tip deflection
    const double theta = P * L * L / (2 * E * I);      // tip rotation
    const double M = P * L;                            // moment at the wall
    const double sigma = M / sec.Wy();                 // max bending stress

    std::printf("\n  I = %.4e m^4, EI = %.4e N m^2\n", I, E * I);
    std::printf("  max bending stress at the wall: %.2f MPa (C24 characteristic strength %.0f MPa)\n",
                sigma / 1e6, timber.fm_k / 1e6);
    std::printf("  shear deflection ignored here: P L/(G Av) = %.3f mm (see tutorial 03)\n",
                P * L / (G * sec.Av()) * 1e3);

    wood::Checker check;
    // Signs: the tip moves down (-z) and rotates positively about +y
    //        (right-hand rule: a rotation about +y turns +x towards -z).
    check("tip deflection uz [mm]", uz_tip * 1e3, -delta * 1e3);
    check("tip rotation ry [mrad]", ry_tip * 1e3, theta * 1e3);
    // Equilibrium: the wall pushes up with P and holds the moment P*L.
    // Reaction moment about +y: it must cancel the load's moment
    // r x F = (L,0,0) x (0,0,-P) = (0, +P L, 0), so My = -P L.
    check("reaction Fz [kN]", R(2) / 1e3, P / 1e3);
    check("reaction My [kNm]", R(4) / 1e3, -M / 1e3);
    check("reaction Fx, Fy, Mx, Mz (sum |.|)", std::fabs(R(0)) + std::fabs(R(1)) + std::fabs(R(3)) + std::fabs(R(5)), 0.0);
    check("element moment My at wall [kNm]", My_support / 1e3, -M / 1e3);
    check("element moment My at tip [kNm]", f(10) / 1e3, 0.0);
    check("element shear Vz at wall [kN]", f(2) / 1e3, P / 1e3);

    // ------------------------------------------------------------------
    // 9. Clean up. The Domain deletes its nodes, elements and loads;
    //    clearAll() deletes the analysis objects.
    // ------------------------------------------------------------------
    analysis.clearAll();
    delete domain;

    return check.summary();
}
