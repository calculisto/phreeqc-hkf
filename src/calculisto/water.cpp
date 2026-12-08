// Properties of water from the IAPWS formulations and the other dielectric
// models (see water.h). This file must not include Phreeqc.h.

#include "water.h"

#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>

#include <calculisto/iapws/r14.hpp>
#include <calculisto/iapws/r6_inverse.hpp>
#include <calculisto/iapws/r8.hpp>
#include <calculisto/hkf/dielectric_constant_sverjensky_2014.hpp>
#include <calculisto/hkf/dielectric_constant_johnson_norton_1991.hpp>
#include <calculisto/hkf/dielectric_constant_uematsu_franck_1980.hpp>

namespace calculisto::phreeqc::water
{
namespace
{
    namespace iapws = calculisto::thermodynamics::iapws;
    namespace dielectric =
        calculisto::thermodynamics::hkf::dielectric_constant;

    // A number for a message.
    std::string
    num (double x)
    {
        char buffer[32];
        std::snprintf (buffer, sizeof buffer, "%.6g", x);
        return buffer;
    }

    std::string
    at (double T, double P)
    {
        return " (T = " + num (T - 273.15) + " C, P = " + num (P / 101325.)
            + " atm)";
    }

    // Density by Newton's method from the given starting point.
    double
    newton_density (double T, double P, double guess)
    {
        try
        {
            return iapws::r6_inverse::density_pt (P, T, guess);
        }
        catch (...)
        {
            throw failure_e ("IAPWS-95: no convergence of the density"
                + at (T, P) + ".");
        }
    }

    // True if rho is on the liquid branch at T (below the critical
    // temperature): denser than the critical density, and mechanically
    // stable (dP/drho > 0).
    bool
    is_liquid (double T, double rho)
    {
        return std::isfinite (rho) && rho > critical_density
            && iapws::r6::d_pressure_d_density_at_temperature_dt (rho, T) > 0;
    }

    // True if rho is on the vapor branch at T: less dense than the critical
    // density, and mechanically stable.
    bool
    is_vapor (double T, double rho)
    {
        return std::isfinite (rho) && rho > 0 && rho < critical_density
            && iapws::r6::d_pressure_d_density_at_temperature_dt (rho, T) > 0;
    }

    // Density of the vapor at T and P (below the saturation pressure, where
    // the vapor is stable): from IF-97's starting point, or else from guess.
    double
    vapor_density (double T, double P, double guess)
    {
        for (int attempt = 0; attempt < 2; ++attempt)
        {
            try
            {
                const double rho = attempt == 0
                    ? iapws::r6_inverse::density_pt (P, T)
                    : iapws::r6_inverse::density_pt (P, T, guess);
                if (is_vapor (T, rho))
                    return rho;
            }
            catch (...)
            {
            }
        }
        throw failure_e ("IAPWS-95: no convergence of the vapor density"
            + at (T, P) + ".");
    }

    double
    massic_gibbs (double T, double rho)
    {
        return iapws::r6::massic_gibbs_free_energy_dt (rho, T);
    }
} // namespace

    const double critical_temperature = iapws::critical_temperature;
    const double critical_pressure = iapws::critical_pressure;
    const double critical_density = iapws::critical_density;

    saturation_t
    saturation (double T)
    {
        try
        {
            const auto [p, rho_l, rho_v] = iapws::r6_inverse::saturation_pressure_t (T);
            if (!(std::isfinite (p) && rho_l > rho_v))
                throw 0;
            return { p, rho_l, rho_v };
        }
        catch (...)
        {
            throw failure_e ("IAPWS-95: no convergence of the saturation "
                "pressure at T = " + num (T - 273.15) + " C.");
        }
    }

    double
    density (double T, double P, const saturation_t* sat)
    {
        double rho;
        if (sat && P < sat->pressure)
        {
            // Metastable liquid: start from the saturated liquid.
            rho = newton_density (T, P, sat->liquid_density);
            if (!is_liquid (T, rho))
                throw failure_e ("IAPWS-95: no liquid water" + at (T, P)
                    + ": the pressure is beyond the limit of the metastable"
                    " liquid (liquid spinodal).");
        }
        else
        {
            rho = iapws::r6_inverse::density_pt (P, T);
            if (sat && !is_liquid (T, rho))
                rho = newton_density (T, P, sat->liquid_density);
        }
        if (!(std::isfinite (rho) && rho > 0))
            throw failure_e ("IAPWS-95: no convergence of the density"
                + at (T, P) + ".");
        return rho;
    }

    double
    d_density_d_pressure (double T, double rho)
    {
        return 1. / iapws::r6::d_pressure_d_density_at_temperature_dt (rho, T);
    }

    double
    solution_saturation_pressure (double T, double aw,
        const saturation_t& pure)
    {
        if (aw >= 1.)
            return pure.pressure;
        if (!(aw > 0.))
            throw failure_e ("Saturation pressure of the solution: water "
                "activity " + num (aw) + " is not positive.");
        // f(P) = g_l(T, P) + R T ln aw - g_v(T, P) (massic), which decreases
        // with P (df/dP = v_l - v_v < 0) and is R T ln aw < 0 at the
        // saturation pressure of pure water: the root is below it, where the
        // liquid is metastable. Below the liquid spinodal there is no liquid,
        // and close to the critical point the spinodal is close to the
        // saturation pressure. Safeguarded Newton's method: the root is kept
        // in [lo, hi], where f(hi) < 0 and either f(lo) > 0 or there is no
        // liquid at lo; a step outside the interval is replaced by a
        // bisection. Starting point: Raoult's law.
        const double RT = iapws::massic_gas_constant * T;
        double hi = pure.pressure, lo = 0.;
        bool lo_is_liquid = false;  // f(lo) > 0 (a root exists below hi)
        double P = aw * pure.pressure;
        double rho_l = pure.liquid_density;
        double rho_v = pure.vapor_density * aw;
        for (int i = 0; i < 200; ++i)
        {
            double next;
            // Initialized for MSVC, whose C4701 doesn't see that rho is set
            // where liquid is true.
            double rho = 0.;
            bool liquid = true;
            try
            {
                rho = iapws::r6_inverse::density_pt (P, T, rho_l);
                liquid = is_liquid (T, rho);
            }
            catch (...)
            {
                liquid = false;
            }
            if (!liquid)
            {
                lo = P;
                lo_is_liquid = false;
                next = 0.5 * (lo + hi);
            }
            else
            {
                rho_l = rho;
                rho_v = vapor_density (T, P, rho_v);
                const double f = massic_gibbs (T, rho_l) + RT * std::log (aw)
                    - massic_gibbs (T, rho_v);
                if (f < 0.)
                    hi = P;
                else
                {
                    lo = P;
                    lo_is_liquid = true;
                }
                next = P - f / (1. / rho_l - 1. / rho_v);
                if (next > lo && next < hi)
                {
                    // Converged on a Newton step (not on a bisection, whose
                    // steps also shrink when the interval collapses onto the
                    // spinodal without containing a root).
                    if (std::fabs (next - P) < 1e-12 * P)
                        return next;
                }
                else
                    next = 0.5 * (lo + hi);
            }
            if (hi - lo < 1e-12 * hi)
            {
                if (lo_is_liquid)
                    return 0.5 * (lo + hi);
                throw failure_e ("IAPWS-95: no liquid water" + at (T, hi)
                    + ": the saturation pressure of the solution (water "
                    "activity " + num (aw) + ") is beyond the limit of the "
                    "metastable liquid (liquid spinodal).");
            }
            P = next;
        }
        throw failure_e ("IAPWS-95: no convergence of the saturation pressure "
            "of the solution" + at (T, P) + ".");
    }

    double
    log_k_h2o_gas (double T, double P, const saturation_t* sat)
    {
        // H2O(g) = H2O(l): ln K = (mu_g(T, 1 atm, ideal gas) - mu_l(T, P)) / RT.
        // The ideal-gas Gibbs energy is that of IAPWS-95 without its residual
        // part, at the density of the ideal gas at 1 atm.
        const double R = iapws::massic_gas_constant;
        const double rho_l = density (T, P, sat);
        const double delta_ig = 101325. / (R * T) / critical_density;
        const double tau = critical_temperature / T;
        const double g_ig = (1. + iapws::r6::detail::phi_0 (delta_ig, tau)) * R * T;
        return (g_ig - massic_gibbs (T, rho_l)) / (R * T * std::numbers::ln10);
    }

    double
    melting_pressure_ice_ih (double T)
    {
        return iapws::r14::ice_ih::melting_pressure_t (T);
    }

    dielectric_t
    dielectric_iapws (double T, double rho, double d_rho_d_p)
    {
        return { iapws::r8::relative_permittivity_dt (rho, T),
            iapws::r8::d_relative_permittivity_d_pressure_at_temperature_dt (
                rho, T, d_rho_d_p) };
    }

    dielectric_t
    dielectric_sverjensky_2014 (double T, double rho, double d_rho_d_p)
    {
        return { dielectric::sverjensky_2014::dielectric_constant_dt (rho, T),
            dielectric::sverjensky_2014::d_dielectric_constant_d_pressure_at_temperature_dt (
                rho, T, d_rho_d_p) };
    }

    dielectric_t
    dielectric_johnson_norton_1991 (double T, double rho, double d_rho_d_p)
    {
        return { dielectric::johnson_norton_1991::dielectric_constant_dt (rho, T),
            dielectric::johnson_norton_1991::d_dielectric_constant_d_pressure_at_temperature_dt (
                rho, T, d_rho_d_p) };
    }

    dielectric_t
    dielectric_uematsu_franck_1980 (double T, double rho, double d_rho_d_p)
    {
        return { dielectric::uematsu_franck_1980::dielectric_constant_dt (rho, T),
            dielectric::uematsu_franck_1980::d_dielectric_constant_d_pressure_at_temperature_dt (
                rho, T, d_rho_d_p) };
    }
} // namespace calculisto::phreeqc::water
