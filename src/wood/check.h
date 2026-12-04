#pragma once
// check.h - compare OpenSees results with hand calculations and print a table.
//
//   wood::Checker check;
//   check("tip deflection [mm]", opensees_value, hand_value);
//   return check.summary();   // 0 if every line passed, 1 otherwise
//
// A line passes when |opensees - hand| <= rel_tol * |hand| + abs_tol.
// The default relative tolerance is 1e-6: for the simple problems in these
// tutorials the finite element answer should match the formula to (almost)
// machine precision, so anything bigger means a real mistake.

#include <cmath>
#include <cstdio>
#include <string>

namespace wood {

class Checker {
public:
    explicit Checker(double rel_tol = 1e-6, double abs_tol = 1e-9) : rel_(rel_tol), abs_(abs_tol)
    {
        std::printf("\n  %-38s %16s %16s %10s\n", "quantity", "OpenSees", "hand calc", "rel. diff");
        std::printf("  %s\n", std::string(86, '-').c_str());
    }

    bool operator()(const std::string &what, double opensees, double hand)
    {
        const double diff = std::fabs(opensees - hand);
        const bool ok = diff <= rel_ * std::fabs(hand) + abs_;
        const double rel = hand != 0.0 ? diff / std::fabs(hand) : diff;
        std::printf("  %-38s %16.6g %16.6g %10.1e  %s\n", what.c_str(), opensees, hand, rel,
                    ok ? "ok" : "<-- MISMATCH");
        ++count_;
        if (!ok) ++failed_;
        return ok;
    }

    int summary() const
    {
        std::printf("  %s\n", std::string(86, '-').c_str());
        if (failed_ == 0)
            std::printf("  all %d checks passed\n\n", count_);
        else
            std::printf("  %d of %d checks FAILED\n\n", failed_, count_);
        return failed_ == 0 ? 0 : 1;
    }

private:
    double rel_, abs_;
    int count_ = 0, failed_ = 0;
};

} // namespace wood
