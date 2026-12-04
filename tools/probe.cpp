// probe.cpp - every OpenSees class this project uses must be reachable from
// here, so tools/find_opensees_sources.py can find the source files for it.
//
// It simply pulls in src/wood/model.cpp (which uses all the OpenSees classes
// of the tutorials). When you use a new OpenSees class somewhere else, add a
// line that uses it below, then re-run the script.

#include "../src/wood/model.cpp"

int main()
{
    wood::Model m;
    const int a = m.add_node(0, 0, 0), b = m.add_node(1, 0, 0);
    m.fix(a, wood::FIXED);
    const int e = m.add_beam(a, b, wood::RectangularSection(0.1, 0.2), wood::C24());
    m.add_nodal_load(b, {0, 0, -1, 0, 0, 0});
    m.add_uniform_load(e, 0, -1);
    m.solve();
    m.displacement(b);
    m.reaction(a);
    m.end_forces(e);
    return 0;
}
