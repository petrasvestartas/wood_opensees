// Tutorial 02 - A glulam floor beam on two supports with a uniform load.
//
// Read README.md in this folder first. This tutorial uses wood::Model (see
// src/wood/model.h), which wraps the OpenSees objects you met in tutorial 01.
//
//              w = 5 kN/m (downwards, over the whole span)
//      | | | | | | | | | | | | | | | | | | | |
//      v v v v v v v v v v v v v v v v v v v v
//      o===================o===================o----> x
//      ^                  mid                  ^
//    pin (node 1)                        roller (last node)
//      <----------------- L = 6 m ------------->
//
// We solve it with 2, 4 and 10 elements and check every node against the
// exact deflection curve, to show that the beam element is exact at its nodes.

#include <cmath>
#include <cstdio>

#include <wood/check.h>
#include <wood/model.h>

int main()
{
    const double L = 6.0;     // span [m]
    const double w = 5000.0;  // uniform load [N/m] = 5 kN/m
    const wood::Timber timber = wood::GL24h();
    const wood::RectangularSection sec(0.140, 0.400);  // 140 x 400 mm

    const double E = timber.E0_mean;
    const double I = sec.Iy();
    const double EI = E * I;
    std::printf("Tutorial 02: simply supported beam, %s, %g x %g mm, L = %g m, w = %g kN/m\n",
                timber.name.c_str(), sec.b * 1e3, sec.h * 1e3, L, w / 1e3);
    std::printf("  EI = %.4e N m^2\n", EI);

    // Exact deflection curve of a simply supported beam under a uniform load
    // (z up, so the beam moves in -z):
    //   uz(x) = - w x (L^3 - 2 L x^2 + x^3) / (24 EI)
    auto uz_exact = [&](double x) { return -w * x * (L * L * L - 2 * L * x * x + x * x * x) / (24 * EI); };

    wood::Checker check;
    for (int n_elem : {2, 4, 10}) {
        wood::Model m;

        // Nodes evenly spaced along x
        for (int i = 0; i <= n_elem; ++i) m.add_node(L * i / n_elem, 0.0, 0.0);
        const int first = 1, last = n_elem + 1, mid = n_elem / 2 + 1;

        // Supports. In 3D we must stop every rigid-body motion:
        //   pin    : ux uy uz held, and rx (twist about the beam axis) held
        //   roller : uy uz held, rx held; ux free so the beam can expand
        // Holding rx at both ends is a "fork support", the usual assumption
        // for timber beams sitting in hangers or on bearings.
        m.fix(first, {true, true, true, true, false, false});
        m.fix(last, {false, true, true, true, false, false});

        for (int i = 1; i <= n_elem; ++i) {
            const int e = m.add_beam(i, i + 1, sec, timber);
            m.add_uniform_load(e, 0.0, -w);  // local z = global Z, so -w is downwards
        }
        m.solve();

        std::printf("  --- %d elements ---\n", n_elem);
        char label[64];

        // Every node against the exact curve
        double max_err = 0.0;
        for (int i = 1; i <= last; ++i) {
            const double x = L * (i - 1) / n_elem;
            const double ex = uz_exact(x);
            max_err = std::fmax(max_err, std::fabs(m.displacement(i)[2] - ex));
        }

        // Hand calculation
        const double delta = 5 * w * L * L * L * L / (384 * EI);  // midspan deflection
        const double theta = w * L * L * L / (24 * EI);           // end rotation
        const double M = w * L * L / 8;                           // midspan moment
        const double R = w * L / 2;                               // each support

        std::snprintf(label, sizeof label, "midspan uz [mm] (%d el.)", n_elem);
        check(label, m.displacement(mid)[2] * 1e3, -delta * 1e3);
        std::snprintf(label, sizeof label, "max |uz - exact| over nodes [mm]");
        check(label, max_err * 1e3, 0.0);
        // At the left support the beam rotates "down to the right": a rotation
        // about +y turns +x towards -z, so ry is positive there.
        std::snprintf(label, sizeof label, "end rotation ry at pin [mrad]");
        check(label, m.displacement(first)[4] * 1e3, theta * 1e3);
        std::snprintf(label, sizeof label, "reaction Fz at pin [kN]");
        check(label, m.reaction(first)[2] / 1e3, R / 1e3);
        std::snprintf(label, sizeof label, "reaction Fz at roller [kN]");
        check(label, m.reaction(last)[2] / 1e3, R / 1e3);
        // Element ending at midspan: its end j moment is the internal moment
        // there. OpenSees reports a sagging moment (bottom in tension) as a
        // negative My at end j; see README.md for why.
        std::snprintf(label, sizeof label, "midspan moment My [kNm]");
        check(label, m.end_forces(mid - 1).My[1] / 1e3, -M / 1e3);
    }

    const int result = check.summary();

    const double delta = 5 * w * L * L * L * L / (384 * EI);
    std::printf("  midspan deflection %.2f mm = L/%.0f   (a common floor limit is L/300 = %.1f mm)\n",
                delta * 1e3, L / delta, L / 300 * 1e3);
    std::printf("  max bending stress %.2f MPa  (GL24h characteristic strength %.0f MPa)\n",
                w * L * L / 8 / sec.Wy() / 1e6, timber.fm_k / 1e6);
    std::printf("\n");
    return result;
}
