// model.cpp - see model.h. Every OpenSees object used here is explained step by
// step in tutorials/01_cantilever/main.cpp.

#include "model.h"

#include <cmath>
#include <stdexcept>
#include <string>

// OpenSees headers
#include <AnalysisModel.h>
#include <Beam3dUniformLoad.h>
#include <Domain.h>
#include <DummyStream.h>
#include <ElasticBeam3d.h>
#include <Information.h>
#include <Linear.h>
#include <LinearCrdTransf3d.h>
#include <LinearSeries.h>
#include <LoadControl.h>
#include <LoadPattern.h>
#include <NodalLoad.h>
#include <Node.h>
#include <PlainHandler.h>
#include <PlainNumberer.h>
#include <ProfileSPDLinDirectSolver.h>
#include <ProfileSPDLinSOE.h>
#include <Response.h>
#include <SP_Constraint.h>
#include <StaticAnalysis.h>
#include <Vector.h>

namespace wood {

namespace {
constexpr int kPattern = 1;  // all loads go into one load pattern

void require(bool ok, const std::string &what)
{
    if (!ok) throw std::runtime_error("wood::Model: " + what);
}
} // namespace

Model::Model() : domain_(new Domain())
{
    // One load pattern whose loads are applied with factor 1.0.
    auto *pattern = new LoadPattern(kPattern);
    pattern->setTimeSeries(new LinearSeries(1, 1.0));
    domain_->addLoadPattern(pattern);
}

// The Domain owns (and deletes) every node, element, constraint and load.
Model::~Model() = default;

int Model::add_node(double x, double y, double z)
{
    const int tag = ++num_nodes_;
    require(domain_->addNode(new Node(tag, 6, x, y, z)), "addNode failed");
    solved_ = false;
    return tag;
}

void Model::fix(int node, const Fixity &fixity)
{
    for (int dof = 0; dof < 6; ++dof)
        if (fixity[dof])
            require(domain_->addSP_Constraint(new SP_Constraint(node, dof, 0.0, true)),
                    "addSP_Constraint failed for node " + std::to_string(node));
    solved_ = false;
}

int Model::add_beam(int node_i, int node_j, const RectangularSection &s, const Timber &t,
                    BeamTheory theory, Vec3 vecxz)
{
    Node *ni = domain_->getNode(node_i);
    Node *nj = domain_->getNode(node_j);
    require(ni && nj, "add_beam: unknown node");

    // vecxz must not be parallel to the beam axis, otherwise the local axes
    // are undefined. Check it here with a clear message.
    const Vector &ci = ni->getCrds(), &cj = nj->getCrds();
    const double ax = cj(0) - ci(0), ay = cj(1) - ci(1), az = cj(2) - ci(2);
    const double cx = ay * vecxz[2] - az * vecxz[1];
    const double cy = az * vecxz[0] - ax * vecxz[2];
    const double cz = ax * vecxz[1] - ay * vecxz[0];
    const double len = std::sqrt(ax * ax + ay * ay + az * az);
    const double vlen = std::sqrt(vecxz[0] * vecxz[0] + vecxz[1] * vecxz[1] + vecxz[2] * vecxz[2]);
    require(len > 0, "add_beam: zero-length beam");
    require(std::sqrt(cx * cx + cy * cy + cz * cz) > 1e-6 * len * vlen,
            "add_beam: vecxz is parallel to the beam axis; pass another vector (e.g. {1,0,0} "
            "for a vertical column)");

    Vector v(3);
    v(0) = vecxz[0];
    v(1) = vecxz[1];
    v(2) = vecxz[2];
    // The element makes its own copy of the transformation, so a local
    // object is fine here.
    const int tag = ++num_elements_;
    LinearCrdTransf3d transf(tag, v);

    ElasticBeam3d *beam = nullptr;
    if (theory == BeamTheory::Timoshenko)
        beam = new ElasticBeam3d(tag, s.A(), t.E0_mean, t.G_mean, s.J(), s.Iy(), s.Iz(), s.Av(),
                                 s.Av(), node_i, node_j, transf);
    else
        beam = new ElasticBeam3d(tag, s.A(), t.E0_mean, t.G_mean, s.J(), s.Iy(), s.Iz(), node_i,
                                 node_j, transf);
    require(domain_->addElement(beam), "addElement failed");
    solved_ = false;
    return tag;
}

void Model::add_nodal_load(int node, const Dofs6 &load)
{
    Vector p(6);
    for (int i = 0; i < 6; ++i) p(i) = load[i];
    require(domain_->addNodalLoad(new NodalLoad(++num_loads_, node, p), kPattern),
            "addNodalLoad failed for node " + std::to_string(node));
    solved_ = false;
}

void Model::add_uniform_load(int element, double wy, double wz, double wx)
{
    require(domain_->getElement(element) != nullptr, "add_uniform_load: unknown element");
    require(domain_->addElementalLoad(new Beam3dUniformLoad(++num_loads_, wy, wz, wx, element),
                                      kPattern),
            "addElementalLoad failed");
    solved_ = false;
}

void Model::solve()
{
    // The analysis objects, in the order OpenSees needs them:
    auto *model = new AnalysisModel();                  // links domain <-> equations
    auto *handler = new PlainHandler();                 // applies the supports (SP constraints)
    auto *numberer = new PlainNumberer();               // numbers the unknowns
    auto *solver = new ProfileSPDLinDirectSolver();     // Cholesky-type direct solver
    auto *soe = new ProfileSPDLinSOE(*solver);          // stores K and F
    auto *algorithm = new Linear();                     // one solve, no iterations
    auto *integrator = new LoadControl(1.0, 1, 1.0, 1.0);  // apply 100 % of the load

    StaticAnalysis analysis(*domain_, *handler, *numberer, *model, *algorithm, *soe, *integrator);
    const int result = analysis.analyze(1);
    analysis.clearAll();  // deletes the analysis objects created above
    require(result == 0, "analysis failed (is the structure supported well enough?)");

    require(domain_->calculateNodalReactions(0) == 0, "calculateNodalReactions failed");
    solved_ = true;
}

Dofs6 Model::displacement(int node) const
{
    require(solved_, "call solve() before reading results");
    Node *n = domain_->getNode(node);
    require(n != nullptr, "displacement: unknown node");
    const Vector &u = n->getDisp();
    return {u(0), u(1), u(2), u(3), u(4), u(5)};
}

Dofs6 Model::reaction(int node) const
{
    require(solved_, "call solve() before reading results");
    Node *n = domain_->getNode(node);
    require(n != nullptr, "reaction: unknown node");
    const Vector &r = n->getReaction();
    return {r(0), r(1), r(2), r(3), r(4), r(5)};
}

BeamEndForces Model::end_forces(int element) const
{
    require(solved_, "call solve() before reading results");
    Element *e = domain_->getElement(element);
    require(e != nullptr, "end_forces: unknown element");

    DummyStream quiet;
    const char *argv[1] = {"localForce"};
    std::unique_ptr<Response> response(e->setResponse(argv, 1, quiet));
    require(response != nullptr, "element does not provide localForce");
    response->getResponse();
    const Vector &f = response->getInformation().getData();

    BeamEndForces out{};
    for (int k = 0; k < 2; ++k) {
        const int o = 6 * k;
        out.N[k] = f(o + 0);
        out.Vy[k] = f(o + 1);
        out.Vz[k] = f(o + 2);
        out.T[k] = f(o + 3);
        out.My[k] = f(o + 4);
        out.Mz[k] = f(o + 5);
    }
    return out;
}

} // namespace wood
