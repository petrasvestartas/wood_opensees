// Tutorial 03 - Why timber beams deflect more than the textbook formula says:
// shear deformation (Euler-Bernoulli vs Timoshenko beam theory).
//
// Read README.md in this folder first.
//
// The same GL24h cantilever, 140 x 400 mm, with a 10 kN tip load, is analysed
// for several spans, from very short and deep (L/h = 2) to long and slender
// (L/h = 20). For each span we run OpenSees twice:
//   * Euler-Bernoulli  (no shear deformation)      delta_b = P L^3 / (3 E I)
//   * Timoshenko       (with shear deformation)    delta   = delta_b + P L / (G Av)
// and check both against the formulas.

#include <cmath>
#include <cstdio>

#include <wood/check.h>
#include <wood/model.h>

namespace {
double tip_deflection(double L, double P, const wood::RectangularSection &sec, const wood::Timber &t,
                      wood::BeamTheory theory)
{
    wood::Model m;
    const int n1 = m.add_node(0.0, 0.0, 0.0);
    const int n2 = m.add_node(L, 0.0, 0.0);
    m.fix(n1, wood::FIXED);
    m.add_beam(n1, n2, sec, t, theory);
    m.add_nodal_load(n2, {0.0, 0.0, -P, 0.0, 0.0, 0.0});
    m.solve();
    return -m.displacement(n2)[2];  // positive = downwards
}
} // namespace

int main()
{
    const double P = 10000.0;  // 10 kN
    const wood::Timber timber = wood::GL24h();
    const wood::RectangularSection sec(0.140, 0.400);
    const double E = timber.E0_mean, G = timber.G_mean;
    const double I = sec.Iy(), Av = sec.Av();

    std::printf("Tutorial 03: shear deformation, %s (E/G = %.1f), %g x %g mm, P = %g kN\n",
                timber.name.c_str(), E / G, sec.b * 1e3, sec.h * 1e3, P / 1e3);
    wood::Checker check;
    const double ratios[] = {2.0, 5.0, 10.0, 20.0};
    double table[4][4];
    for (int k = 0; k < 4; ++k) {
        const double L = ratios[k] * sec.h;
        const double d_bend = P * L * L * L / (3 * E * I);  // Euler-Bernoulli
        const double d_shear = P * L / (G * Av);            // extra from shear
        table[k][0] = L;
        table[k][1] = d_bend;
        table[k][2] = d_shear;
        table[k][3] = d_shear / (d_bend + d_shear);

        char label[64];
        std::snprintf(label, sizeof label, "L/h=%-4g Euler-Bernoulli [mm]", ratios[k]);
        check(label, tip_deflection(L, P, sec, timber, wood::BeamTheory::EulerBernoulli) * 1e3,
              d_bend * 1e3);
        std::snprintf(label, sizeof label, "L/h=%-4g Timoshenko [mm]", ratios[k]);
        check(label, tip_deflection(L, P, sec, timber, wood::BeamTheory::Timoshenko) * 1e3,
              (d_bend + d_shear) * 1e3);
        // Algebra check of the shortcut formula used in README.md
        std::snprintf(label, sizeof label, "L/h=%-4g shear/bending ratio", ratios[k]);
        check(label, d_shear / d_bend, 0.3 * (E / G) / (ratios[k] * ratios[k]));
    }
    const int result = check.summary();

    std::printf("  %6s %8s %14s %14s %14s\n", "L/h", "L [m]", "bending [mm]", "shear [mm]", "shear share");
    for (int k = 0; k < 4; ++k)
        std::printf("  %6g %8.2f %14.3f %14.3f %13.1f%%\n", ratios[k], table[k][0], table[k][1] * 1e3,
                    table[k][2] * 1e3, table[k][3] * 100);
    // For a rectangle: shear / bending = 3 E I / (G Av L^2) = 0.3 (E/G) (h/L)^2
    std::printf("\n  shear / bending deflection = 0.3 (E/G) (h/L)^2 for a rectangular section.\n"
                "  Timber, E/G = %.1f, L/h = 10: %.1f %% extra.  Steel, E/G = 2.6: %.1f %% extra.\n\n",
                E / G, 0.3 * (E / G) / 100 * 100, 0.3 * 2.6 / 100 * 100);
    return result;
}
