#pragma once
// section.h - geometric properties of a solid rectangular timber cross-section.
//
// Orientation convention used everywhere in this project (and by OpenSees'
// 3D beam elements):
//
//              local z  (up for a horizontal beam, see Model::add_beam)
//                ^
//                |
//         +------+------+
//         |      |      |
//         |      |      |   h  = depth, measured along local z
//         |      +------+--> local y
//         |             |
//         |             |
//         +-------------+
//               b          b  = width, measured along local y
//
//   Iy = b h^3 / 12   bending about local y  -> the STRONG axis
//   Iz = h b^3 / 12   bending about local z  -> the weak axis
//
// A load along local z (e.g. gravity on a floor beam) bends the beam about
// local y, so it is resisted by Iy.

#include <algorithm>
#include <stdexcept>

namespace wood {

struct RectangularSection {
    double b;  // [m] width  (along local y)
    double h;  // [m] depth  (along local z)

    RectangularSection(double width, double depth) : b(width), h(depth)
    {
        if (b <= 0 || h <= 0) throw std::invalid_argument("section dimensions must be positive");
    }

    // Area [m^2]
    double A() const { return b * h; }

    // Second moments of area [m^4]
    double Iy() const { return b * h * h * h / 12.0; }  // strong axis
    double Iz() const { return h * b * b * b / 12.0; }  // weak axis

    // Elastic section moduli [m^3]: stress = moment / W
    double Wy() const { return b * h * h / 6.0; }
    double Wz() const { return h * b * b / 6.0; }

    // Shear area [m^2] for a rectangle: kappa * A with kappa = 5/6.
    // Used by Timoshenko beams (shear deformation), see tutorial 03.
    double Av() const { return 5.0 / 6.0 * A(); }

    // Saint-Venant torsion constant [m^4] of a solid rectangle.
    // With t = shorter side and w = longer side:
    //   J = w t^3 / 3 * (1 - 0.63 t/w + 0.0525 (t/w)^5)
    // (Roark's Formulas for Stress and Strain, torsion of a solid rectangle;
    //  error below about 0.5 % against the exact series solution.)
    double J() const
    {
        const double t = std::min(b, h), w = std::max(b, h);
        const double r = t / w;
        return w * t * t * t / 3.0 * (1.0 - 0.63 * r + 0.0525 * r * r * r * r * r);
    }
};

} // namespace wood
