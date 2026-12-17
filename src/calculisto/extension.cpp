// Lifetime of the extension, and the hooks called by PHREEQC (see hooks.h).
//
// Phase 2 of doc/plan.md: the water models of CALCULISTO_WATER_MODEL (IAPWS-95
// equation of state, and the IAPWS R8-97, Sverjensky et al. 2014, Johnson and
// Norton 1991 and Uematsu and Franck 1980 dielectric constants), the log K of
// H2O(g) from IAPWS-95, the validity warnings, and the LLNL tables beyond
// their temperatures.
// Phase 3: the log K of reactions from the HKF data.
//
// Units: PHREEQC's (C, atm) at the interface, SI (K, Pa, kg/m3) in water.h.

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

#include "access.h"
#include "messages.h"

    namespace
calculisto::phreeqc
{
namespace
{
    // Relative margin below the saturation pressure of pure water beyond which
    // the water properties are reported as those of metastable liquid water.
        constexpr double
    metastable_margin = 1e-3;

    // Comparisons with the limits of validity ranges, with a relative
    // tolerance: a limit given in bar or C is reached from an input in atm
    // or K only within rounding (5000 bar is 4934.62 atm).
        bool
    above (double x, double limit)
    {
        return x > limit + 1e-9 * std::fabs (limit);
    }

        bool
    below (double x, double limit)
    {
        return x < limit - 1e-9 * std::fabs (limit);
    }

    // The term Γ = -log(1 + 0.0180153 m*) of the activity model
    // helgeson_nacl (Oelkers and Helgeson, 1990, eq. B-2), m* the sum of the
    // molalities of the solute species, from their moles and the mass of
    // water (kg); and the factor of its relaxation in the iterations.
        double
    gamma_term (double moles, double water)
    {
        return -std::log10 (1 + 0.0180153 * moles / water);
    }

        constexpr double
    gamma_relaxation = 0.5;

    // Issues a warning once per simulation for each key (doc/plan.md,
    // "Validity ranges").
        void
    warn_once (
          Phreeqc& p
        , extension& e
        , std::string const& key
        , std::string const& message
    )
    {
            int const
        simulation = access::simulation (p);
            auto const
        it = e.warned.find (key);
        if (it != e.warned.end () && it->second == simulation)
            return;
        e.warned[key] = simulation;
        access::warning (p, message);
    }

    // Saturation of pure water at T < critical temperature (cached).
        water::saturation_t const&
    saturation (extension& e, double T)
    {
            auto&
        c = e.saturation_cache;
        if (c.T != T)
        {
            c.value = water::saturation (T);
            c.T = T;
        }
        return c.value;
    }

    // Saturation pressure of the solution (cached), Pa.
        double
    solution_saturation (extension& e, double T, double aw)
    {
            auto&
        c = e.solution_saturation_cache;
        if (c.T != T || c.aw != aw)
        {
            c.pressure = water::solution_saturation_pressure (
                  T
                , aw
                , saturation (e, T)
            );
            c.T = T;
            c.aw = aw;
        }
        return c.pressure;
    }

    // IAPWS-95 density and its pressure derivative (cached).
        void
    iapws_density (
          extension& e
        , double T
        , double P
        , double& rho
        , double& d_rho_d_P_at_T
    )
    {
            auto&
        c = e.density_cache;
        if (c.T != T || c.P != P)
        {
                water::saturation_t const*
            sat = T < water::critical_temperature
                ? &saturation (e, T)
                : nullptr;
            c.rho = water::density (T, P, sat);
            c.d_rho_d_P_at_T
                = water::d_density_d_pressure_at_temperature (T, c.rho);
            c.T = T;
            c.P = P;
        }
        rho = c.rho;
        d_rho_d_P_at_T = c.d_rho_d_P_at_T;
    }

    // Validity range of IAPWS-95 (R6-95): the stable fluid region from the
    // melting curve to 1273 K, at pressures up to 1000 MPa.
        void
    check_iapws95 (Phreeqc& p, extension& e, double T, double P)
    {
            std::string const
        range = "IAPWS-95 is valid from the melting curve "
            "to 1000 C, at pressures up to 1000 MPa (9869 atm)";
        if (above (T, 1273.15))
            warn_once (
                  p
                , e
                , "iapws95.T"
                , "Temperature above the validity "
                  "range of IAPWS-95" + at (T, P) + ": " + range + "."
            );
        if (above (P, 1000e6))
            warn_once (
                  p
                , e
                , "iapws95.P"
                , "Pressure above the validity "
                  "range of IAPWS-95" + at (T, P) + ": " + range + "."
            );
        // Supercooled water: below the melting curve of ice Ih.
        if (T < 251.165
            || (T < 273.16 && P < water::melting_pressure_ice_ih (T)))
            warn_once (
                  p
                , e
                , "iapws95.supercooled"
                , "Supercooled water"
                  + at (T, P) + ": metastable, and outside the validity range "
                  "of IAPWS-95, which extrapolates there (" + range + ")."
            );
    }

    // Validity range of the dielectric models other than PHREEQC's.
        void
    check_dielectric (Phreeqc& p, extension& e, double T, double P)
    {
            double const
        tc = T - kelvin;
        switch (e.dielectric)
        {
        case dielectric_model::iapws:
            // R8-97: stable fluid from the melting curve to 873 K, up to
            // 1000 MPa; estimates for the supercooled liquid down to 238 K.
            if (above (T, 873.15) || above (P, 1000e6) || below (T, 238.15))
                warn_once (
                      p
                    , e
                    , "iapws_dielectric.range"
                    , "Outside the "
                      "validity range of the IAPWS dielectric constant (R8-97)"
                      + at (T, P)
                      + ": it is valid from the melting curve to "
                      "600 C, at pressures up to 1000 MPa (9869 atm)."
                );
            else if (T < 251.165
                || (T < 273.16 && P < water::melting_pressure_ice_ih (T)))
                warn_once (
                      p
                    , e
                    , "iapws_dielectric.supercooled"
                    , "Supercooled "
                      "water" + at (T, P) + ": the IAPWS dielectric constant "
                      "(R8-97) only gives estimates below the melting curve."
                );
            break;
        case dielectric_model::sverjensky_2014:
            if (below (tc, 100.) || above (tc, 1200.) || below (P, 100e6)
                || above (P, 6000e6))
                warn_once (
                      p
                    , e
                    , "sverjensky_2014.range"
                    , "Outside the validity range of the dielectric constant "
                      "of Sverjensky et al. (2014)" + at (T, P)
                      + ": the authors state explicitly that this empirical "
                      "equation should not be used outside 100 to 1200 C and "
                      "1 to 60 kbar (Sverjensky et al., 2014, p. 131, after "
                      "eq. 8). The results are not reliable there."
                );
            break;
        case dielectric_model::johnson_norton_1991:
        {
            // Johnson et al. (1992), Fig. 2: 0 to 1000 C, 1 to 5000 bar,
            // densities of water from 0.05 to 1.10 g/cm3.
                double
              rho
            , d_rho_d_P_at_T;
            iapws_density (e, T, P, rho, d_rho_d_P_at_T);
            if (below (tc, 0.) || above (tc, 1000.) || below (P, 1e5)
                || above (P, 5000e5) || below (rho, 50.) || above (rho, 1100.))
                warn_once (
                      p
                    , e
                    , "johnson_norton_1991.range"
                    , "Outside the validity range of the dielectric constant "
                      "of Johnson and Norton (1991)" + at (T, P)
                      + ", density of water " + num (rho / 1e3)
                      + " g/cm3: it is valid from 0 to 1000 C, 1 to 5000 bar, "
                      "and densities from 0.05 to 1.10 g/cm3 (Johnson et al., "
                      "1992)."
                );
            break;
        }
        case dielectric_model::uematsu_franck_1980:
        {
            // Uematsu and Franck (1980): 273.15 to 823.15 K, densities up to
            // 1150 kg/m3, about 500 MPa.
                double
              rho
            , d_rho_d_P_at_T;
            iapws_density (e, T, P, rho, d_rho_d_P_at_T);
            if (below (T, 273.15) || above (T, 823.15) || above (rho, 1150.)
                || above (P, 500e6))
                warn_once (
                      p
                    , e
                    , "uematsu_franck_1980.range"
                    , "Outside the validity range of the dielectric constant "
                      "of Uematsu and Franck (1980)" + at (T, P)
                      + ", density of water " + num (rho / 1e3)
                      + " g/cm3: it is valid from 0 to 550 C, densities up to "
                      "1.15 g/cm3 and pressures up to about 500 MPa (4935 atm)."
                );
            break;
        }
        case dielectric_model::phreeqc:
            break;
        }
    }

    // True if rxn is the dissolution reaction of the gas H2O(g): H2O(g) = H2O.
        bool
    is_h2o_gas (Phreeqc& p, CReaction const& rxn)
    {
            auto const&
        t = rxn.token;
        return t.size () >= 2 && t[0].s == nullptr && t[0].name
            && std::strcmp (t[0].name, "H2O(g)") == 0
            && t[1].s == access::s_h2o (p) && t[1].coef == 1.
            && (t.size () == 2 || t[2].s == nullptr);
    }

    // True when the water model allows HKF: IAPWS-95 and a dielectric model
    // based on the density of water.
        bool
    hkf_water_model (extension const& e)
    {
        return e.eos == water_eos::iapws95
            && e.dielectric != dielectric_model::phreeqc;
    }

    // Sets the HKF calculator to the state of water at T (K) and P (Pa), with
    // the selected dielectric model and reference values of water; returns
    // the density of water, kg/m3.
        double
    set_hkf_state (extension& e, double T, double P)
    {
            double
          rho
        , d_rho_d_P_at_T;
        iapws_density (e, T, P, rho, d_rho_d_P_at_T);
            hkf_logk::dielectric
        model = hkf_logk::dielectric::iapws_r8_97;
        if (e.dielectric == dielectric_model::sverjensky_2014)
            model = hkf_logk::dielectric::sverjensky_2014;
        else if (e.dielectric == dielectric_model::johnson_norton_1991)
            model = hkf_logk::dielectric::johnson_norton_1991;
        else if (e.dielectric == dielectric_model::uematsu_franck_1980)
            model = hkf_logk::dielectric::uematsu_franck_1980;
        e.hkf.set_state (T, P, rho, model);
        e.hkf.set_water_reference (e.hkf_water);
        return rho;
    }

    // Molar volume (cm3/mol) of an aqueous species with HKF data at T (K)
    // and P (Pa), at ionic strength mu (doc/plan.md, "Decisions", molar
    // volumes with HKF): V = V°(HKF) + z^2 A_v sqrt(I) / 2, in the extended
    // form with b_Av, plus the ionic-strength terms vmi1...vmi4, as in
    // Phreeqc::calc_vm (b_Av and vmi default to 0). With
    // LLNL_AQUEOUS_MODEL_PARAMETERS tables (without -use_phreeqc_dha_dhb),
    // the activity coefficients do not depend on pressure: V = V°(HKF).
    // The calculator must be set to T and P.
        double
    hkf_volume (
          Phreeqc& p
        , extension& e
        , species const* s
        , hkf_data::aqueous_species const& data
        , double T
        , double P
        , double mu
    )
    {
            double
        V = e.hkf.volume (s->name, data, s->z) * 1e6;
            double const
        tc = T - kelvin;
        if (s->z != 0)
        {
                double
              rho
            , d_rho_d_P_at_T;
            iapws_density (e, T, P, rho, d_rho_d_P_at_T);
            if (tc > 350 && P / 1e5 < 1000 && rho >= 350)
                warn_once (
                      p
                    , e
                    , "hkf.volume.charged"
                    , "HKF: volumes of "
                      "charged species above 350 C below 1000 bar" + at (T, P)
                      + ": the uncertainties of the derivatives of the g "
                      "function are too large there, and SUPCRT92 computes "
                      "only the Gibbs energy of charged species (e.g. "
                      + std::string (s->name) + ")."
                );
        }
        if (!access::llnl_temp (p).empty () && !access::use_phreeqc_dha_dhb (p))
            return V;
        if (s->z == 0)
        {
            return V;
        }
            double const
          sqrt_mu = std::sqrt (mu)
        , z2 = s->z * s->z;
            double const
          DH_Av = access::DH_Av (p)
        , DH_B = access::DH_B (p);
        if (s->logk[b_Av] < 1e-5)
            V += z2 * 0.5 * DH_Av * sqrt_mu;
        else
            V += z2 * 0.5 * DH_Av * sqrt_mu
                / (1 + s->logk[b_Av] * DH_B * sqrt_mu);
        if (s->logk[vmi1] != 0.0 || s->logk[vmi2] != 0.0
            || s->logk[vmi3] != 0.0)
        {
                double const
            TK_s = tc + 45.15;
                double const
            bi = s->logk[vmi1] + s->logk[vmi2] / TK_s
                + s->logk[vmi3] * TK_s;
            V += s->logk[vmi4] == 1.0 ? bi * mu
                                      : bi * std::pow (mu, s->logk[vmi4]);
        }
        return V;
    }

    // The elemental composition of a PHREEQC species or phase.
        hkf_data::composition
    composition_of (std::vector <elt_list> const& elements)
    {
            hkf_data::composition
        c;
        for (auto const& e : elements)
        {
            if (e.elt == nullptr)
                break;
            if (e.coef != 0)
                c[e.elt->name] += e.coef;
        }
        return c;
    }

    // Checks, once, that the SUPCRT92 entry given to a PHREEQC species or
    // phase, plus its waters of hydration (-hydration, aqueous species
    // only), has the same elemental composition (a species written
    // differently, as H4SiO4 and SiO2,aq without -hydration 2, would give a
    // wrong log K).
        void
    check_formula (
          extension& e
        , std::string const& key
        , char const* name
        , std::string source
        , hkf_data::composition supcrt
        , std::vector <elt_list> const& phreeqc
        , bool species = false
        , double hydration = 0
    )
    {
        if (supcrt.empty () || e.formulas_checked.contains (key))
            return;
        if (hydration != 0)
        {
            supcrt["H"] += 2 * hydration;
            supcrt["O"] += hydration;
            std::erase_if (
                  supcrt
                , [] (auto const& x) {
                      return std::fabs (x.second) < 1e-6;
                  }
            );
            source += " with -hydration " + num (hydration);
        }
            auto const
        c = composition_of (phreeqc);
            bool
        same = c.size () == supcrt.size ();
        for (auto const& [element, n] : supcrt)
        {
                auto const
            it = c.find (element);
            same = same && it != c.end () && std::fabs (it->second - n) < 1e-6;
        }
        if (!same)
        {
            // An aqueous species that differs by n H2O may be the same
            // species written with other waters of hydration.
                std::string
            hint;
            if (species)
            {
                    auto
                diff = c;
                for (auto const& [element, n] : supcrt)
                    diff[element] -= n;
                std::erase_if (
                      diff
                    , [] (auto const& x) {
                          return std::fabs (x.second) < 1e-6;
                      }
                );
                if (diff.size () == 2 && diff.contains ("H")
                    && diff.contains ("O")
                    && std::fabs (diff["H"] - 2 * diff["O"]) < 1e-6)
                    hint = " The difference is " + num (diff["O"])
                        + " H2O: if "
                        "the species is the same, written with other waters "
                        "of hydration, add -hydration "
                        + num (diff["O"] + hydration) + ".";
            }
            throw failure_e ("HKF data of " + std::string (name)
                + " (" + source + "): its composition, "
                + hkf_data::to_string (supcrt) + ", differs from that of "
                + name + ", " + hkf_data::to_string (c) + "." + hint);
        }
        e.formulas_checked.insert (key);
    }

    // A token of a PHREEQC reaction: its species (null for the phase of a
    // phase reaction), name and coefficient.
        struct
    token_t
    {
            species const*
        s;
            char const*
        name;
            double
        coef;
    };

    // Validity ranges of the HKF equations and of the data of the species
    // and phases of a reaction (doc/plan.md, "Validity ranges"; Johnson et
    // al., 1992; question 12 of doc/TODO.md). rho in kg/m3.
        void
    check_hkf (
          Phreeqc& p
        , extension& e
        , std::vector <token_t> const& tokens
        , double T
        , double P
        , double rho
    )
    {
            species const*
        h2o = access::s_h2o (p);
            species const*
        hplus = access::s_hplus (p);
            species const*
        eminus = access::s_eminus (p);
            double const
          tc = T - kelvin
        , P_bar = P / 1e5
        , D = rho / 1e3;
            std::string const
        where = " (T = " + num (tc) + " C, P = "
            + num (P / atm) + " atm, density of water " + num (D) + " g/cm3)";
        for (auto const& t : tokens)
        {
            if (t.s == nullptr)
            {
                // A mineral or a gas.
                    auto const&
                data = e.hkf_phases.at (t.name).data;
                    double
                t_max = 0;
                if (auto const* g
                    = std::get_if <hkf_data::hkf::data_gas_t> (&data))
                    t_max = g->T_max;
                else
                {
                        auto const&
                    m = std::get <hkf_data::hkf::data_mineral_t> (data);
                    t_max = m.T[static_cast <std::size_t> (
                          m.max_phase_transition_count
                    )];
                }
                if (t_max > 0 && T > t_max)
                    warn_once (
                          p
                        , e
                        , std::string ("hkf.tmax.") + t.name
                        , "HKF: "
                          + std::string (t.name)
                          + " above the maximum temperature "
                          "of its heat capacity coefficients, "
                          + num (t_max - kelvin) + " C" + where
                          + ": its properties are " "extrapolated."
                    );
                if (above (P_bar, 10000))
                    warn_once (
                          p
                        , e
                        , "hkf.phase.P"
                        , "HKF: minerals and gases "
                          "above 10 kbar" + where + ": their properties are "
                          "extrapolated (Helgeson et al., 1978; e.g. "
                          + std::string (t.name) + ")."
                    );
                continue;
            }
            if (t.s == h2o || t.s == hplus || t.s == eminus)
            {
                continue;
            }
                std::string const
            name = t.s->name;
            // The reference terms of aqueous species, omega (Z + 1) and
            // omega Y at 25 C, 1 bar, are computed with the selected
            // dielectric model, whatever the conditions of the calculation.
            if (e.dielectric == dielectric_model::sverjensky_2014)
                warn_once (
                      p
                    , e
                    , "hkf.sverjensky_2014.reference"
                    , "HKF with the dielectric constant of Sverjensky et al. "
                      "(2014): the Born functions of the reference state of "
                      "aqueous species (25 C, 1 bar) are computed with it, "
                      "outside its validity range, whatever the conditions of "
                      "the calculation. The authors state explicitly that this "
                      "empirical equation should not be used outside 100 to "
                      "1200 C and 1 to 60 kbar (Sverjensky et al., 2014, "
                      "p. 131, after eq. 8); the properties of aqueous species "
                      "may not be reliable (e.g. " + name + ")."
                );
            if (above (tc, 1000) || above (P_bar, 5000))
                warn_once (
                      p
                    , e
                    , "hkf.aqueous.range"
                    , "HKF: aqueous species beyond 1000 C or 5 kbar" + where
                      + ": their parameters were fitted with data up to about "
                      "1000 C and 5 kbar, and are extrapolated "
                      "(e.g. " + name + ")."
                );
            if (t.s->z != 0)
            {
                if (D < 0.35)
                    warn_once (
                          p
                        , e
                        , "hkf.charged.density"
                        , "HKF: density of "
                          "water below 0.35 g/cm3" + where
                          + ": the g function "
                          "of charged species (Shock et al., 1992) is not "
                          "constrained by data there, and SUPCRT92 does not "
                          "compute charged species (e.g. " + name + ")."
                    );
                else if (tc > 350 && tc < 400 && P_bar < 500)
                    warn_once (
                          p
                        , e
                        , "hkf.charged.critical"
                        , "HKF: between 350 and 400 C below 500 bar" + where
                          + ": near the critical point, the uncertainties of "
                          "the g function are too large for the properties of "
                          "charged species, which SUPCRT92 does not compute "
                          "there (e.g. " + name + ")."
                    );
            }
            else if (D < 0.05)
                warn_once (
                      p
                    , e
                    , "hkf.neutral.density"
                    , "HKF: density of water "
                      "below 0.05 g/cm3" + where
                      + ": the properties of neutral "
                      "species are extrapolated, and SUPCRT92 does not compute "
                      "them (e.g. " + name + ")."
                );
        }
    }

    // A reaction that keeps the log K of the database (its log K expression)
    // although HKF data are present: one of its species or phases has no
    // HKF data (for example a Thermoddem entry without HKF parameters).
    // Warns once per simulation, and again outside the range in which such
    // expressions are usually fitted (0 to 300 C, along the saturation curve).
    // Identity reactions, and those of H2O, H+, e-, exchange and surface
    // species, are not concerned.
        void
    warn_fallback (
          Phreeqc& p
        , extension& e
        , std::vector <token_t> const& tokens
        , double T
        , double P
    )
    {
            token_t const&
        t0 = tokens[0];
        if (t0.s != nullptr && t0.s->type != AQ)
            return;
        if (tokens.size () == 2 && tokens[1].s == t0.s && t0.s != nullptr)
            return;
        for (auto const& t : tokens)
        {
            if (t.s != nullptr && t.s->type >= EX)
                return;
        }
            std::string const
        name = t0.s ? t0.s->name : (t0.name ? t0.name : "?");
        warn_once (
              p
            , e
            , "hkf.fallback"
            , "HKF: some species or phases have no "
              "HKF data (or a species of their reaction has none): their log K "
              "is computed from the database's log K expression (e.g. " + name
              + ")."
        );
            double const
        tc = T - kelvin;
            double const
        p_sat = T < water::critical_temperature
            ? saturation (e, T).pressure : 0.;
        if (tc < 0. || tc > 300. || P > 1.05 * std::max (atm, p_sat))
            warn_once (
                  p
                , e
                , "hkf.fallback.range"
                , "HKF: log K of species or phases without HKF data, computed "
                  "from the database's log K expressions" + at (T, P)
                  + ": such expressions are usually fitted from 0 to 300 C "
                  "along the saturation curve, and may be inaccurate here "
                  "(e.g. " + name + ")."
            );
    }

    // The log K of a reaction from the HKF data (doc/plan.md, "Computing log K
    // with HKF"), when every token has HKF data (H2O, H+ and e- have
    // theirs implicitly) and at least one has explicit data. tokens[0] is
    // the species or phase defined by the reaction; the others are such that
    //   for a species: log a_0 = log K + sum (coef_i log a_i)
    //   for a phase:   log K = sum (coef_i log a_i)
    // Returns false, leaving log K to PHREEQC, otherwise.
        bool
    hkf_log_k (
          Phreeqc& p
        , extension& e
        , std::vector <token_t> const& tokens
        , double T
        , double P
        , LDBLE& logk
    )
    {
        if (tokens.empty () || !e.has_hkf_data ())
        {
            return false;
        }
            species const*
        h2o = access::s_h2o (p);
            species const*
        hplus = access::s_hplus (p);
            species const*
        eminus = access::s_eminus (p);
            bool const
        phase_reaction = tokens[0].s == nullptr;

        // Coverage, before computing anything.
            char const*
        with_data = nullptr;   // a token with explicit data
        for (auto const& t : tokens)
        {
            if (t.s == nullptr)
            {
                if (!t.name || !e.hkf_phases.contains (t.name))
                {
                    warn_fallback (p, e, tokens, T, P);
                    return false;
                }
                with_data = t.name;
            }
            else if (t.s == h2o || t.s == hplus || t.s == eminus)
                continue;
            else if (!e.hkf_species.contains (t.s->name))
            {
                warn_fallback (p, e, tokens, T, P);
                return false;
            }
            else
                with_data = t.s->name;
        }
        if (!with_data)
            return false;

        if (!hkf_water_model (e))
        {
            access::fatal (
                  p
                , std::string ("HKF data (") + with_data + ") "
                  "require -eos iapws95 and a dielectric model based on the "
                  "density of water (-dielectric iapws, sverjensky_2014, "
                  "johnson_norton_1991 or uematsu_franck_1980) in "
                  "CALCULISTO_WATER_MODEL."
            );
            return false;
        }

            std::string
        failure;
        try
        {
                double const
            rho = set_hkf_state (e, T, P);

            // G of each token, J/mol.
                auto const
            gibbs = [&] (token_t const& t) {
                if (t.s == nullptr)
                {
                        auto const&
                    data = e.hkf_phases.at (t.name);
                    if (!data.elements.empty ())
                        if (phase const* ph = access::phase_bsearch (p, t.name))
                            check_formula (
                                  e
                                , std::string ("p:") + t.name
                                , t.name
                                , data.source
                                , data.elements
                                , ph->next_elt
                            );
                    return e.hkf.phase (t.name, data);
                }
                if (t.s == h2o)
                    return e.hkf.water ();
                if (t.s == hplus)
                    return 0.;
                if (t.s == eminus)
                {
                    return e.hkf.electron ();
                }
                    auto const&
                data = e.hkf_species.at (t.s->name);
                check_formula (
                      e
                    , std::string ("s:") + t.s->name
                    , t.s->name
                    , data.source
                    , data.elements
                    , t.s->next_elt
                    , true
                    , data.hydration
                );
                if (data.charge_known && data.data.charge != t.s->z)
                    throw failure_e ("HKF data of "
                        + std::string (t.s->name) + " (" + data.source
                        + "): charge " + num (data.data.charge)
                        + ", while the species has " "charge " + num (t.s->z)
                        + ".");
                return e.hkf.species (t.s->name, data, t.s->z);
            };
                double
            sum = 0;     // sum (coef_i G_i), i > 0
            for (std::size_t i = 1; i < tokens.size (); ++i)
            {
                sum += tokens[i].coef * gibbs (tokens[i]);
            }
                double const
            G0 = gibbs (tokens[0]);
                double const
            RT_ln10 = hkf_logk::gas_constant * T * std::numbers::ln10;
            // Species: formation of tokens[0] from the others; phase:
            // dissolution of tokens[0] into the others.
            logk = (phase_reaction ? G0 - sum : sum - G0) / RT_ln10;
            if (!std::isfinite (logk))
                throw failure_e (std::string ("HKF: invalid log K for ")
                    + (tokens[0].s ? tokens[0].s->name : tokens[0].name)
                    + at (T, P) + ".");
            check_hkf (p, e, tokens, T, P, rho);
            return true;
        }
        catch (failure_e const& x)
        {
            failure = x.what ();
        }
        catch (std::exception const& x)
        {
            failure = std::string ("HKF: ") + x.what () + at (T, P) + ".";
        }
        access::fatal (p, failure);
        return false;
    }
} // namespace

    extension*
copy (extension const* src)
{
    return src ? new extension (*src) : nullptr;
}

    void
destroy (extension* ext)
{
    delete ext;
}

    bool
water_model_selected (Phreeqc const& p)
{
        extension const*
    e = access::ext (p);
    return e && !e->all_phreeqc ();
}

    LDBLE
max_pressure (Phreeqc const& p, LDBLE phreeqc_max)
{
    // Not a validity limit (the models' own warnings report those), but a guard
    // against the runaway pressures of the iterations: 6 GPa, the upper limit
    // of the widest-ranging model available, the dielectric constant of
    // Sverjensky et al. (2014). Beyond it, the IAPWS dielectric constant
    // becomes meaningless (at 25 C it falls from 164 at 6 GPa to 0.006 at
    // 20 GPa).
        constexpr double
    max_atm = 6000e6 / atm;
        extension const*
    e = access::ext (p);
    return e && e->eos != water_eos::phreeqc ? max_atm : phreeqc_max;
}

// calc_rho_0: density, compressibility and saturation pressure of water, with
// the contract of Phreeqc::calc_rho_0 (doc/plan.md, "Side effects of the hooked
// functions"): returns the density in g/cm3, writes rho_0 and rho_0_sat in
// kg/m3, kappa_0 in 1/atm, p_sat in atm, and patm_x (the pressure, raised to
// the saturation pressure of the solution).
    bool
calc_rho_0 (Phreeqc& p, LDBLE tc, LDBLE pa, LDBLE& result)
{
        extension*
    e = access::ext (p);
    if (!e || e->all_phreeqc ())
    {
        return false;
    }
    // Not all_phreeqc: -eos iapws95 (-eos phreeqc allows only -dielectric
    // phreeqc, see read_water_model).
        std::string
    failure;
    try
    {
            double const
        T = tc + kelvin;
            double const
        ah2o = access::ah2o_x (p);
            double const
        aw = ah2o <= 1. ? ah2o : 1.;
            bool const
        subcritical = T < water::critical_temperature;
            double
        p_sat = 0.;  // atm
        if (subcritical)
        {
            p_sat = solution_saturation (*e, T, aw) / atm;
                double const
            solution_pa = access::solution_pressure (p);
            if (pa < p_sat || (solution_pa >= 0. && solution_pa < p_sat))
                pa = p_sat;
        }
        else
            warn_once (
                  p
                , *e
                , "iapws95.supercritical"
                , "Temperature above "
                  "the critical temperature of water" + at (T, pa * atm)
                  + ": there is no liquid-vapor equilibrium, and the "
                  "pressure is not raised to a saturation pressure."
            );
        if (!access::gas_phase_in (p))
        {
            access::patm_x (p) = pa;
        }

            double const
        P = pa * atm;
            double
          rho
        , d_rho_d_P_at_T;
        iapws_density (*e, T, P, rho, d_rho_d_P_at_T);
        access::rho_0 (p) = std::max (rho, 0.01);
        access::rho_0_sat (p)
            = subcritical ? saturation (*e, T).liquid_density : rho;
        access::kappa_0 (p) = d_rho_d_P_at_T / rho * atm;
        access::p_sat (p) = p_sat;

        // Metastable liquid: more than 0.1 % below the saturation pressure of
        // pure water. Every solution is slightly below it at saturation (its
        // water activity is slightly below 1); the margin keeps the warning for
        // differences that matter (about aw < 0.999).
        if (subcritical && P < (1. - metastable_margin)
                * saturation (*e, T).pressure)
            warn_once (
                  p
                , *e
                , "iapws95.metastable"
                , "Water properties are "
                  "those of metastable liquid water (P = " + num (pa)
                  + " atm, below the saturation pressure of pure water, "
                  + num (saturation (*e, T).pressure / atm) + " atm, at "
                  + num (tc) + " C)."
            );
        check_iapws95 (p, *e, T, P);
        result = access::rho_0 (p) / 1e3;
        return true;
    }
    catch (failure_e const& x)
    {
        failure = x.what ();
    }
    access::fatal (p, failure);
    return false;
}

// calc_dielectrics: dielectric constant and the quantities derived from it,
// with the formulas of Phreeqc::calc_dielectrics and the same contract, for the
// dielectric models other than PHREEQC's.
    bool
calc_dielectrics (Phreeqc& p, LDBLE tc, LDBLE pa, LDBLE& result)
{
        extension*
    e = access::ext (p);
    if (!e || e->all_phreeqc ())
    {
        return false;
    }
        double const
      T = tc + kelvin
    , P = pa * atm;
    if (e->dielectric == dielectric_model::phreeqc)
    {
        // PHREEQC's dielectric constant, with the IAPWS-95 density.
        if (tc > 350.)
            warn_once (
                  p
                , *e
                , "phreeqc_dielectric.T"
                , "PHREEQC's "
                  "dielectric constant of water (Bradley and Pitzer, 1979) "
                  "is fitted up to 350 C" + at (T, P) + ": it is evaluated "
                  "at 350 C."
            );
        return false;
    }

        std::string
    failure;
    try
    {
        // Density (kg/m3), its pressure derivative, and the compressibility
        // (1/atm).
        // A density-based dielectric model: -eos iapws95 (see
        // read_water_model).
            double
          rho
        , d_rho_d_P_at_T;
        iapws_density (*e, T, P, rho, d_rho_d_P_at_T);
            double const
        kappa = d_rho_d_P_at_T / rho * atm;

            water::dielectric_t
        d {};
        switch (e->dielectric)
        {
        case dielectric_model::iapws:
            d = water::dielectric_iapws (T, rho, d_rho_d_P_at_T);
            break;
        case dielectric_model::sverjensky_2014:
            d = water::dielectric_sverjensky_2014 (T, rho, d_rho_d_P_at_T);
            break;
        case dielectric_model::johnson_norton_1991:
            d = water::dielectric_johnson_norton_1991 (T, rho, d_rho_d_P_at_T);
            break;
        case dielectric_model::uematsu_franck_1980:
            d = water::dielectric_uematsu_franck_1980 (T, rho, d_rho_d_P_at_T);
            break;
        case dielectric_model::phreeqc:
            break;
        }
        check_dielectric (p, *e, T, P);
        if (!(d.eps > 1.) || !std::isfinite (d.d_eps_d_pressure_at_temperature))
        {
            throw failure_e ("Dielectric constant of water: "
                "invalid value " + num (d.eps) + at (T, P) + ".");
        }

        // The formulas of Phreeqc::calc_dielectrics.
            double const
        eps = d.eps;
            double const
        rho_gcm3 = rho / 1e3;
            double const
        e2_DkT = 1.671008e-3 / (eps * T);
        access::eps_r (p) = eps;
            double&
        DH_B = access::DH_B (p);
        DH_B = std::sqrt (8 * pi * AVOGADRO * e2_DkT * rho_gcm3 / 1e3);
        access::DH_A (p) = DH_B * e2_DkT / (2. * access::LOG_10 (p));
        if (access::pitzer_model (p) || access::sit_model (p))
        {
            access::A0 (p) = DH_B * e2_DkT / 6.0;
            if (access::pitzer_model (p) && access::aphi (p) != nullptr)
            {
                access::calc_pitz_param (p, access::aphi (p), T, 298.15);
                access::A0 (p) = access::aphi (p)->p;
            }
        }
        // d(ln eps)/dP in 1/atm, and d(eps)/dP in 1/bar.
            double const
        d_eps_d_P_at_T = d.d_eps_d_pressure_at_temperature;
            double const
        d_ln_eps_d_P_at_T_per_atm = d_eps_d_P_at_T * atm / eps;
            double const
        d_eps_d_P_at_T_per_bar = d_eps_d_P_at_T * 1e5;
        access::DH_Av (p) = DH_B * e2_DkT * R_LITER_ATM * 1e3 * T
            * (d_ln_eps_d_P_at_T_per_atm - kappa / 3.);
        DH_B /= 1e8;
        access::a_llnl (p) = access::DH_A (p);
        access::b_llnl (p) = DH_B;
        access::ZBrn (p) = (-1 / eps + 1.0) * 41.84004;
        access::QBrn (p) = d_eps_d_P_at_T_per_bar / eps / eps * 41.84004;
        access::dgdP (p) = 0;
        result = OK;
        return true;
    }
    catch (failure_e const& x)
    {
        failure = x.what ();
    }
    access::fatal (p, failure);
    return false;
}

// Each calculation starts its relaxation of Γ (see gammas) afresh, not from the
// Γ of the calculation made before: the results don't depend on the order of
// the calculations (in PhreeqcRM, on which cells a worker computed before).
    void
calculation_started (Phreeqc& p)
{
        extension*
    e = access::ext (p);
    if (!e)
    {
        return;
    }
    e->activity_gamma = std::numeric_limits <double>::quiet_NaN ();
}

// The limits of the activity model on the composition of the solution, checked
// once PHREEQC's model has converged (during the iterations, the ionic strength
// and the species can be far from the solution's): compared with Pitzer et al.
// (1984) up to 6 mol/kg; NaCl-dominated solutions (Oelkers and Helgeson, 1990).
    void
model_converged (Phreeqc& p)
{
        extension*
    e = access::ext (p);
    if (!e || e->activity != activity_model::helgeson_nacl)
    {
        return;
    }
        double const
    I = access::mu_x (p);
        double
      I_na_cl = 0
    , moles = 0;
    for (species const* s : access::s_x (p))
    {
        if (s->type == AQ || s->type == HPLUS)
        {
            moles += s->moles;
            if (std::strcmp (s->name, "Na+") == 0
                || std::strcmp (s->name, "Cl-") == 0)
                I_na_cl += 0.5 * s->moles * s->z * s->z;
        }
    }
        double const
    water = access::mass_water_aq_x (p);
    I_na_cl /= water;
        double const
      T = access::tk_x (p)
    , P = access::patm_x (p) * atm;
    // The relaxed Γ (see gammas) agrees with the composition.
        double const
    Gamma = gamma_term (moles, water);
    if (!std::isnan (e->activity_gamma)
        && std::fabs (e->activity_gamma - Gamma) > 1e-6)
        warn_once (
              p
            , *e
            , "helgeson_nacl.Gamma"
            , "Activity model "
              "helgeson_nacl: the term Gamma of the converged solution ("
              + num (e->activity_gamma) + ") differs from its value for its "
              "composition (" + num (Gamma) + ")" + at (T, P) + "."
        );
    if (I > 6. * (1 + 1e-3))
        warn_once (
              p
            , *e
            , "helgeson_nacl.I"
            , "Activity model "
              "helgeson_nacl at an ionic strength of " + num (I)
              + " mol/kgw" + at (T, P) + ": it was compared with measured "
              "activity coefficients of NaCl up to 6 mol/kg only (Oelkers "
              "and Helgeson, 1990)."
        );
    if (I > 0.1 && I_na_cl < 0.5 * I)
        warn_once (
              p
            , *e
            , "helgeson_nacl.nacl"
            , "Activity model "
              "helgeson_nacl: Na+ and Cl- make less than half of the "
              "ionic strength (" + num (I) + " mol/kgw" + at (T, P)
              + "); the model is for NaCl-dominated solutions (its "
              "parameters are those of NaCl)."
        );
}

// A calculation has failed to converge with every set of convergence parameters
// (doc/plan.md, "Activity model", convergence). Unless INCREMENTAL_REACTIONS is
// true, PHREEQC starts each reaction step from the initial state of its
// reactants: the pH and pe of the solution, at the solution's own temperature.
// Far from that state, the first iterations reach absurd ionic strengths;
// PHREEQC's activity models recover through huge activity coefficients there
// (Davies' -0.3 I term), helgeson_nacl only while b_gamma of NaCl is positive
// (below about 740 C at 5 kb). The warning, before PHREEQC's error, gives the
// remedy.
    void
convergence_failed (Phreeqc& p)
{
        extension*
    e = access::ext (p);
    if (!e || e->activity != activity_model::helgeson_nacl)
    {
        return;
    }
        double const
      T = access::tk_x (p)
    , P = access::patm_x (p) * atm;
        std::string
    b_gamma;
    try
    {
        set_hkf_state (*e, T, P);
            double const
        b = e->hkf.nacl_activity ().b_gamma;
        b_gamma = std::string (b < 0 ? ", and b_gamma of NaCl is negative "
            "here (" : " (b_gamma of NaCl ") + num (b) + ")";
    }
    catch (std::exception const&)
    {
    }
    access::warning (
          p
        , "Activity model helgeson_nacl: the calculation "
          "did not converge" + at (T, P) + ". PHREEQC starts each "
          "reaction step from the initial state of its reactants (the pH "
          "and pe of the solution, at its own temperature), unless "
          "INCREMENTAL_REACTIONS is true; far from that state, the "
          "iterations can reach absurd ionic strengths, from which "
          "helgeson_nacl, unlike PHREEQC's activity models, may not "
          "recover" + b_gamma + ". Reach these conditions in steps that "
          "each start from the previous one: INCREMENTAL_REACTIONS true, "
          "or SAVE and USE between simulations."
    );
}

// Molar volumes of the aqueous species: PHREEQC's, except for the species with
// HKF data (hkf_volume). PHREEQC's own calc_vm is called first (this hook then
// returns false to it), so that every species without HKF data keeps its volume
// and every side effect is kept.
    bool
calc_vm (Phreeqc& p, LDBLE tc, LDBLE pa)
{
        extension*
    e = access::ext (p);
    if (!e || e->in_calc_vm || e->hkf_species.empty ()
        || !hkf_water_model (*e))
        return false;
    e->in_calc_vm = true;
        struct
    reset
    {
            bool&
        flag;
        ~reset () { flag = false; }
    } guard { e->in_calc_vm };
    access::calc_vm (p, tc, pa);

        std::string
    failure;
    try
    {
            double const
          T = tc + kelvin
        , P = pa * atm;
            double const
        mu = access::mu_x (p);
            species const*
        h2o = access::s_h2o (p);
            bool
        state = false;
        e->phreeqc_volumes.clear ();
        for (species* s : access::s_x (p))
        {
            if (s == h2o || s->type >= EMINUS)
            {
                continue;
            }
                auto const
            it = e->hkf_species.find (s->name);
            if (it == e->hkf_species.end ())
                continue;
            if (!state)
            {
                set_hkf_state (*e, T, P);
                state = true;
            }
                double const
            V = hkf_volume (p, *e, s, it->second, T, P, mu);
            e->phreeqc_volumes[s->name] = s->logk[vm_tc];
            s->rxn_x.logk[vm_tc] = V;
            s->logk[vm_tc] = V;
        }
        return true;
    }
    catch (failure_e const& x)
    {
        failure = x.what ();
    }
    catch (std::exception const& x)
    {
        failure = std::string ("HKF: ") + x.what ()
            + at (tc + kelvin, pa * atm) + ".";
    }
    access::fatal (p, failure);
    return false;
}

    LDBLE
delta_v_volume (Phreeqc const& p, species const* s)
{
        extension const*
    e = access::ext (p);
    if (e && !e->phreeqc_volumes.empty ())
    {
            auto const
        it = e->phreeqc_volumes.find (s->name);
        if (it != e->phreeqc_volumes.end ())
            return it->second;
    }
    return s->logk[vm_tc];
}

// The molar volume of one species (Basic VM): HKF's for a species with HKF
// data, at tc and pa, with the current A_v and B (as PHREEQC's).
    bool
calc_vm0 (
      Phreeqc& p
    , char const* species_name
    , LDBLE tc
    , LDBLE pa
    , LDBLE mu
    , LDBLE& result
)
{
        extension*
    e = access::ext (p);
    if (!e || e->hkf_species.empty () || !hkf_water_model (*e))
    {
        return false;
    }
        species*
    s = access::s_search (p, species_name);
    if (!s || s == access::s_h2o (p) || s->in == FALSE
        || s->type >= EMINUS)
    {
        return false;
    }
        auto const
    it = e->hkf_species.find (s->name);
    if (it == e->hkf_species.end ())
    {
        return false;
    }
        std::string
    failure;
    try
    {
        // The pressure is raised to the saturation pressure of pure water
        // (below the critical temperature), or to the pressure of the solution
        // (above), where liquid water exists: PHREEQC asks for volumes at 1 atm
        // (in calc_SC) at any temperature.
            double const
        T = tc + kelvin;
            double
        P = pa * atm;
        if (T < water::critical_temperature)
            P = std::max (P, saturation (*e, T).pressure);
        else
            P = std::max (P, access::patm_x (p) * atm);
        set_hkf_state (*e, T, P);
        result = hkf_volume (p, *e, s, it->second, T, P, mu);
        return true;
    }
    catch (failure_e const& x)
    {
        failure = x.what ();
    }
    catch (std::exception const& x)
    {
        failure = std::string ("HKF: ") + x.what ()
            + at (tc + kelvin, pa * atm) + ".";
    }
    access::fatal (p, failure);
    return false;
}

// The log K of H2O(g) from IAPWS-95 when it is selected (doc/plan.md, "IAPWS
// water"); the log K from the HKF data when every species of the reaction has
// them; otherwise PHREEQC's.
    bool
k_calc (
      Phreeqc& p
    , CReaction const& rxn
    , LDBLE tempk
    , LDBLE presPa
    , LDBLE& logk
)
{
        extension*
    e = access::ext (p);
    if (!e)
        return false;
    if (e->eos != water_eos::iapws95 || !is_h2o_gas (p, rxn))
    {
        // The tokens up to the terminating one (null species, after the first).
            std::vector <token_t>
        tokens;
            auto const&
        t = rxn.token;
        for (std::size_t i = 0; i < t.size (); ++i)
        {
            if (i > 0 && t[i].s == nullptr)
                break;
            tokens.push_back ({ t[i].s, t[i].name, t[i].coef });
        }
        return hkf_log_k (p, *e, tokens, tempk, presPa, logk);
    }
        std::string
    failure;
    try
    {
            water::saturation_t const*
        sat = tempk < water::critical_temperature
            ? &saturation (*e, tempk)
            : nullptr;
        logk = water::log_k_h2o_gas (tempk, presPa, sat);
        return true;
    }
    catch (failure_e const& x)
    {
        failure = x.what ();
    }
    access::fatal (p, failure);
    return false;
}

// PHREEQC's working reaction (a redox couple, in print_eh): its tokens all are
// species.
    bool
k_calc (
      Phreeqc& p
    , reaction_temp const& rxn
    , std::size_t count
    , LDBLE tempk
    , LDBLE presPa
    , LDBLE& logk
)
{
        extension*
    e = access::ext (p);
    if (!e)
    {
        return false;
    }
        std::vector <token_t>
    tokens;
    for (std::size_t i = 0; i < count && i < rxn.token.size (); ++i)
    {
        if (rxn.token[i].s == nullptr)
            return false;
        tokens.push_back (
              { rxn.token[i].s, rxn.token[i].name, rxn.token[i].coef }
        );
    }
    return hkf_log_k (p, *e, tokens, tempk, presPa, logk);
}

// With HKF data, log K depends on pressure through the Gibbs energies.
    bool
logk_depends_on_pressure (Phreeqc const& p)
{
        extension const*
    e = access::ext (p);
    return e && e->has_hkf_data ();
}

// Activity coefficients of the aqueous species with the model of Helgeson,
// Kirkham and Flowers (1981), revised by Oelkers and Helgeson (1990), for
// NaCl-dominated solutions (doc/plan.md, "Activity model"):
//   charged species: log γ = −A z² √I / (1 + å B √I) + Γ + b_γ I,
//   neutral species: log γ = Γ,
// with Γ = −log(1 + 0.0180153 m*), m* the sum of the molalities of the solute
// species, A and B from the selected water model, and b_γ and å of NaCl at T
// and P (hkf_logk::calculator::nacl_activity). Replaces lg and dg (moles
// d(ln γ)/dI, for PHREEQC's Jacobian) computed by Phreeqc::gammas; Γ depends
// on m*, not on I, and is left out of dg.
    void
gammas (Phreeqc& p, LDBLE mu)
{
        extension*
    e = access::ext (p);
    if (!e || e->activity != activity_model::helgeson_nacl)
        return;
    if (!hkf_water_model (*e))
    {
        access::fatal (
              p
            , "CALCULISTO_ACTIVITY_MODEL: -model helgeson_nacl "
              "requires -eos iapws95 and a dielectric model based on the "
              "density of water (-dielectric iapws, sverjensky_2014, "
              "johnson_norton_1991 or uematsu_franck_1980) in "
              "CALCULISTO_WATER_MODEL."
        );
        return;
    }
        std::string
    failure;
    try
    {
            double const
          T = access::tk_x (p)
        , P = access::patm_x (p) * atm;
        set_hkf_state (*e, T, P);
            auto const
        nacl = e->hkf.nacl_activity ();
            double const
          A = access::DH_A (p)
        , B = access::DH_B (p);
            double const
          I = mu > 0 ? mu : 1e-10
        , sqrt_I = std::sqrt (I);

        // Moles of solute species.
            double
        moles = 0;
        for (species const* s : access::s_x (p))
        {
            if (s->type == AQ || s->type == HPLUS)
                moles += s->moles;
        }
            double const
        water = access::mass_water_aq_x (p);
        // Γ depends on the molalities of all the solute species, neutral ones
        // included, a dependence that PHREEQC's Jacobian ignores (it knows the
        // activity coefficients' dependence on the ionic strength only): with
        // much neutral solute (CO2 at high pressure), the iterations diverge. Γ
        // is relaxed: each iteration moves it halfway to its value for the
        // current composition. At convergence, both agree (checked by
        // model_converged). While PHREEQC computes derivatives numerically
        // (perturbing the unknowns, calculating_deriv), Γ is kept: the
        // derivatives see it constant, as the analytical Jacobian does.
        // A calculation starts from Γ = 0, its value for the zero molalities
        // that Phreeqc::set gives the species (calculation_started): at the
        // first call, from revise_guesses, the moles are still those of the
        // calculation made before.
            double const
        target = gamma_term (moles, water);
            double
        Gamma = e->activity_gamma;
        if (std::isnan (Gamma))
            Gamma = gamma_term (0, water);
        else if (!access::calculating_deriv (p))
            Gamma += gamma_relaxation * (target - Gamma);
        e->activity_gamma = Gamma;

        for (species* s : access::s_x (p))
        {
            if (s->type != AQ && s->type != HPLUS)
                continue;
            if (s->z == 0)
            {
                s->lg = Gamma;
                s->dg = 0;
                continue;
            }
                double const
            z2 = s->z * s->z;
                double const
            den = 1 + nacl.ion_size * B * sqrt_I;
            s->lg = -A * z2 * sqrt_I / den + Gamma + nacl.b_gamma * I;
            s->dg = (-A * z2 / (2 * sqrt_I * den * den) + nacl.b_gamma)
                * access::LOG_10 (p) * s->moles;
        }

        // Validity (Oelkers and Helgeson, 1990): b_γ to 1000 °C and 5 kb. The
        // limits on the composition are checked on the converged solution
        // (model_converged).
            double const
        tc = T - kelvin;
        if (above (tc, 1000.) || above (P, 5000e5))
            warn_once (
                  p
                , *e
                , "helgeson_nacl.range"
                , "Activity model "
                  "helgeson_nacl beyond 1000 C or 5 kb" + at (T, P) + ": its "
                  "extended term parameter b_gamma is extrapolated "
                  "(Oelkers and Helgeson, 1990, give it to 1000 C and 5 kb)."
            );
        return;
    }
    catch (failure_e const& x)
    {
        failure = x.what ();
    }
    catch (std::exception const& x)
    {
        failure = std::string ("Activity model helgeson_nacl: ") + x.what ();
    }
    access::fatal (p, failure);
}

    LDBLE
llnl_temperature (Phreeqc& p, LDBLE tc)
{
        auto const&
    t = access::llnl_temp (p);
        extension*
    e = access::ext (p);
    if (!e || t.empty () || (tc >= t.front () && tc <= t.back ()))
    {
        return tc;
    }
        double const
    used = tc < t.front () ? t.front () : t.back ();
    warn_once (
          p
        , *e
        , "llnl.T"
        , "Temperature (" + num (tc) + " C) outside "
          "the range of the LLNL_AQUEOUS_MODEL_PARAMETERS tables ("
          + num (t.front ()) + " to " + num (t.back ())
          + " C): their values at "
          + num (used) + " C are used."
    );
    return used;
}
} // namespace calculisto::phreeqc
