// Compares PHREEQC's own water properties with those of IAPWS
// (CALCULISTO_WATER_MODEL -eos iapws95, hence -dielectric iapws), within the
// validity range of PHREEQC's fits, and writes the comparison in Markdown on
// the standard output.
//
// Usage: compare_water DATABASE_DIRECTORY > doc/water_comparison.md
//
// Both models are evaluated by PHREEQC itself (phreeqc.dat, pure water), and
// the values are those PHREEQC uses: rho_0, eps_r, kappa_0, DH_A, DH_B, DH_Av,
// the pressure (raised to the saturation pressure), and the log K of H2O(g).

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "access.h"

using calculisto::phreeqc::access;

namespace
{
    std::string
    read_file (const std::string& path)
    {
        std::ifstream file (path);
        std::ostringstream text;
        text << file.rdbuf ();
        return text.str ();
    }

    struct instance
    {
        std::unique_ptr<Phreeqc> p = std::make_unique<Phreeqc> ();

        explicit instance (const std::string& database)
        {
            std::ostream* sink = new std::ostringstream;   // deleted by PHRQ_io
            p->Get_phrq_io ()->Set_output_ostream (sink);
            p->Get_phrq_io ()->Set_error_ostream (sink);
            p->Get_phrq_io ()->Set_log_ostream (sink);
            p->Get_phrq_io ()->Set_screen_on (false);
            p->do_initialize ();
            p->Get_phrq_io ()->push_istream (new std::istringstream (database));
            if (p->read_database () != 0)
                throw std::runtime_error ("database not loaded");
            p->Get_phrq_io ()->clear_istream ();
        }

        void
        run (const std::string& input)
        {
            p->Get_phrq_io ()->push_istream (new std::istringstream (input));
            const int errors = p->run_simulations ();
            p->Get_phrq_io ()->clear_istream ();
            if (errors != 0)
                throw std::runtime_error ("PHREEQC run failed:\n" + input);
        }
    };

    // The water properties PHREEQC uses, for pure water at tc (C) and pa
    // (atm, raised to the saturation pressure).
    struct properties
    {
        double P, rho, eps, kappa, A, B, Av, logk_h2o_g;
    };

    properties
    evaluate (instance& i, double tc, double pa)
    {
        char input[200];
        std::snprintf (input, sizeof input,
            "SOLUTION 1\n    temp %.6g\n    pressure %.6g\nEND\n", tc, pa);
        i.run (input);
        Phreeqc& p = *i.p;
        return { access::patm_x (p), access::rho_0 (p), access::eps_r (p),
            access::kappa_0 (p), access::DH_A (p), access::DH_B (p),
            access::DH_Av (p), p.calc_logk_p ("H2O(g)") };
    }

    // Relative difference, IAPWS - PHREEQC, in percent.
    double
    rel (double iapws, double phreeqc)
    {
        return 100. * (iapws - phreeqc) / phreeqc;
    }

    std::string
    f (const char* format, double x)
    {
        char buffer[32];
        std::snprintf (buffer, sizeof buffer, format, x);
        return buffer;
    }

    // A signed percentage, rounded to 2 significant digits beyond 1 %.
    std::string
    pct (double x)
    {
        return f (std::fabs (x) < 0.0095 ? "%+.3f" : std::fabs (x) < 10
            ? "%+.2f" : "%+.1f", x);
    }

    struct row
    {
        double tc, pa;
        properties ph, ia;
    };

    // Largest absolute difference of each quantity over a set of rows.
    struct maxima
    {
        double P = 0, rho = 0, eps = 0, kappa = 0;
        double A = 0, B = 0, Av = 0, logk = 0;

        void
        add (const row& r)
        {
            P = std::max (P, std::fabs (rel (r.ia.P, r.ph.P)));
            rho = std::max (rho, std::fabs (rel (r.ia.rho, r.ph.rho)));
            eps = std::max (eps, std::fabs (rel (r.ia.eps, r.ph.eps)));
            kappa = std::max (kappa, std::fabs (rel (r.ia.kappa, r.ph.kappa)));
            A = std::max (A, std::fabs (rel (r.ia.A, r.ph.A)));
            B = std::max (B, std::fabs (rel (r.ia.B, r.ph.B)));
            Av = std::max (Av, std::fabs (rel (r.ia.Av, r.ph.Av)));
            logk = std::max (logk,
                std::fabs (r.ia.logk_h2o_g - r.ph.logk_h2o_g));
        }
    };

    void
    print_table (const std::vector<row>& rows, bool saturation)
    {
        std::cout << "| T (°C) | P (atm), PHREEQC | " << (saturation
            ? "P (atm), IAPWS | ΔP | " : "")
            << "ρ (g/cm³), PHREEQC | ρ, IAPWS | Δρ | ε, PHREEQC | ε, IAPWS "
               "| Δε | Δκ | ΔA | ΔB | ΔA_v | Δlog K(H₂O(g)) |\n";
        std::cout << "|---:|---:|" << (saturation ? "---:|---:|" : "")
            << "---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|\n";
        for (const auto& r : rows)
        {
            std::cout << "| " << f ("%g", r.tc) << " | " << f ("%.4g", r.ph.P)
                << " | ";
            if (saturation)
                std::cout << f ("%.4g", r.ia.P) << " | "
                    << pct (rel (r.ia.P, r.ph.P)) << " % | ";
            std::cout << f ("%.5f", r.ph.rho) << " | " << f ("%.5f", r.ia.rho)
                << " | " << pct (rel (r.ia.rho, r.ph.rho)) << " % | "
                << f ("%.3f", r.ph.eps) << " | " << f ("%.3f", r.ia.eps)
                << " | " << pct (rel (r.ia.eps, r.ph.eps)) << " % | "
                << pct (rel (r.ia.kappa, r.ph.kappa)) << " % | "
                << pct (rel (r.ia.A, r.ph.A)) << " % | "
                << pct (rel (r.ia.B, r.ph.B)) << " % | "
                << pct (rel (r.ia.Av, r.ph.Av)) << " % | "
                << f ("%+.4f", r.ia.logk_h2o_g - r.ph.logk_h2o_g) << " |\n";
        }
        std::cout << '\n';
    }
} // namespace

int
main (int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: compare_water DATABASE_DIRECTORY\n";
        return 2;
    }
    const std::string database
        = read_file (std::string (argv[1]) + "/phreeqc.dat");
    instance phreeqc (database), iapws (database);
    iapws.run ("CALCULISTO_WATER_MODEL\n    -eos iapws95\nEND\n");

    // Along the saturation curve (P raised to the saturation pressure of
    // each model), within PHREEQC's range: 0-350 C (dielectric constant;
    // the density is fitted up to 374 C).
    std::vector<row> saturation;
    for (double tc : { 0.01, 10., 25., 50., 75., 100., 125., 150., 175., 200.,
             225., 250., 275., 300., 325., 350. })
        saturation.push_back ({ tc, 1., evaluate (phreeqc, tc, 1.),
            evaluate (iapws, tc, 1.) });
    // At higher pressures: PHREEQC's density is fitted from 0 to 300 C up to
    // 1000 atm.
    std::vector<row> pressure;
    for (double pa : { 100., 500., 1000. })
        for (double tc : { 0.01, 25., 50., 100., 150., 200., 250., 300. })
            pressure.push_back ({ tc, pa, evaluate (phreeqc, tc, pa),
                evaluate (iapws, tc, pa) });

    maxima ms, mp, m25;
    for (const auto& r : saturation)
    {
        ms.add (r);
        if (r.tc <= 250.)
            m25.add (r);
    }
    for (const auto& r : pressure)
        mp.add (r);

    std::cout << R"(# PHREEQC's water properties compared with IAPWS

This file is generated by `tools/water_comparison/compare_water` (see
"Regenerating this file" at the end): do not edit it by hand.

It compares, within the validity range of PHREEQC's own fits, the water
properties that PHREEQC uses by default with those of
`CALCULISTO_WATER_MODEL -eos iapws95` (which selects `-dielectric iapws`):

| Quantity | PHREEQC (default) | IAPWS (`-eos iapws95`) |
|---|---|---|
)"
        "| density ρ, compressibility κ | Wagner and Pruss (2002) at"
        " saturation, plus a pressure polynomial; 0–374 °C at saturation,"
        " 0–300 °C up to 1000 atm | IAPWS-95 (R6-95) |\n"
        "| saturation pressure | empirical fit,"
        " `exp(11.6702 - 3816.44 / (T - 46.13))` | IAPWS-95 (equality of the"
        " Gibbs energies) |\n"
        "| dielectric constant ε | Bradley and Pitzer (1979), 0–350 °C"
        " | IAPWS R8-97 |\n"
        "| Debye-Hückel A, B, A_v | from ρ, κ and ε (the same formulas in both"
        " cases) | idem |\n"
        "| log K of `H2O(g)` | `phreeqc.dat` (analytical expression)"
        " | IAPWS-95 |\n"
        R"(
All values are those PHREEQC uses for pure water (`phreeqc.dat`), at the
pressure given in the tables, raised to the saturation pressure when it is
lower. Differences (Δ) are IAPWS − PHREEQC, relative (in %) except for log K
(absolute, in log units). A_v is the Debye-Hückel limiting slope of the molar
volume (`DH_Av`), which uses the pressure derivatives of ε and ρ.

## Summary

Largest absolute differences:

)"
        "| Quantity | Saturation, 0–250 °C | Saturation, 0–350 °C"
        " | 100–1000 atm, 0–300 °C |\n"
        "|---|---:|---:|---:|\n";
    // c < 0: not applicable.
    auto line = [] (const char* name, double a, double b, double c,
                    bool percent = true)
    {
        const char* u = percent ? " %" : "";
        // Two significant digits, without exponent.
        auto g = [] (double x) { return f (x < 10 ? "%.2g" : "%.0f", x); };
        std::cout << "| " << name << " | " << g (a) << u << " | " << g (b) << u
            << " | " << (c < 0 ? std::string ("—") : g (c) + u) << " |\n";
    };
    line ("saturation pressure", m25.P, ms.P, -1.);
    line ("density ρ", m25.rho, ms.rho, mp.rho);
    line ("compressibility κ", m25.kappa, ms.kappa, mp.kappa);
    line ("dielectric constant ε", m25.eps, ms.eps, mp.eps);
    line ("Debye-Hückel A", m25.A, ms.A, mp.A);
    line ("Debye-Hückel B", m25.B, ms.B, mp.B);
    line ("Debye-Hückel A_v", m25.Av, ms.Av, mp.Av);
    line ("log K of H₂O(g) (log units)", m25.logk, ms.logk, mp.logk, false);

    std::cout << R"(
In short:

- **Density**: the two models agree within a few hundredths of a percent
  everywhere (PHREEQC's fit is based on IAPWS-95).
- **Saturation pressure**: within 0.2 % up to 250 °C; PHREEQC's empirical
  fit then drifts, to about 4 % at 350 °C.
- **Compressibility**: within a few percent up to 275 °C; closer to the
  critical point (374 °C), the compressibility of IAPWS-95 rises much faster
  than PHREEQC's pressure polynomial allows (more than twice PHREEQC's value at
  350 °C on the saturation curve).
- **Dielectric constant**: within about 1 % (Bradley and Pitzer's fit against
  R8-97); the Debye-Hückel A and B follow (A varies as ε^-3/2, B as ε^-1/2),
  so activity coefficients differ very little.
- **A_v** (limiting slope of the molar volumes) differs the most: it combines
  the compressibility and the pressure derivative of ε, both sensitive. A few
  percent up to 300 °C, much more near the critical point. It affects the
  molar volumes of ions, hence the solution density and the pressure
  dependence of log K, not the activity coefficients.
- **log K of `H2O(g)`**: within about 0.01 log unit, that is about 2 % on the
  equilibrium vapor pressure. At high pressure, the difference also includes
  the pressure dependence of the liquid (Poynting effect), which IAPWS-95
  includes and `phreeqc.dat`'s expression does not.

## Along the saturation curve

Pure water at 1 atm, raised to the saturation pressure of each model (above
100 °C, the two models therefore give slightly different pressures, ΔP).

)";
    print_table (saturation, true);
    std::cout << "## At higher pressures\n\n"
                 "Within PHREEQC's density fit: 0–300 °C, up to 1000 atm.\n\n";
    for (double pa : { 100., 500., 1000. })
    {
        std::cout << "### " << f ("%g", pa) << " atm\n\n";
        std::vector<row> rows;
        for (const auto& r : pressure)
            if (r.pa == pa)
                rows.push_back (r);
        print_table (rows, false);
    }
    std::cout << R"(## Regenerating this file

```sh
cmake --build build/current/build --target compare_water
build/current/build/tools/water_comparison/compare_water phreeqc3/database \
    > doc/water_comparison.md
```
)";
    return 0;
}
