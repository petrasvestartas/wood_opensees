#pragma once
// timber.h - stiffness and strength values of common European timber grades.
//
// All values are in SI base units: Pa (N/m^2) and kg/m^3.
//   1 MPa = 1 N/mm^2 = 1e6 Pa
//
// For a linear-elastic analysis (what OpenSees does in these tutorials) only
// the stiffness values matter:
//   E0_mean  modulus of elasticity parallel to the grain (mean value)
//   G_mean   shear modulus (mean value)
// Eurocode 5 uses mean stiffness values for deflection checks (serviceability)
// and for the internal force distribution in most ultimate-limit-state checks.
// The 5 % values (E0_05) are used for stability checks such as buckling.
//
// Strength values (fm_k, fv_k) are characteristic values. They are included so
// the tutorials can compare a computed stress with what the wood can carry,
// but a real design check also needs kmod, gamma_M, size factors, etc.

#include <string>

namespace wood {

struct Timber {
    std::string name;
    double E0_mean;   // [Pa]     modulus of elasticity parallel to grain, mean
    double E0_05;     // [Pa]     modulus of elasticity parallel to grain, 5 % fractile
    double G_mean;    // [Pa]     shear modulus, mean
    double rho_k;     // [kg/m3]  density, characteristic
    double rho_mean;  // [kg/m3]  density, mean
    double fm_k;      // [Pa]     bending strength, characteristic
    double fv_k;      // [Pa]     shear strength, characteristic
};

// Solid softwood, strength class C24 (EN 338:2016, Table 1).
inline Timber C24()
{
    return {"C24 (EN 338)", 11000e6, 7400e6, 690e6, 350.0, 420.0, 24e6, 4.0e6};
}

// Homogeneous glued laminated timber GL24h (EN 14080:2013, Table 5).
inline Timber GL24h()
{
    return {"GL24h (EN 14080)", 11500e6, 9600e6, 650e6, 385.0, 420.0, 24e6, 3.5e6};
}

} // namespace wood
