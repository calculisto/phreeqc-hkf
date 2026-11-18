// Properties of water from the IAPWS formulations and the other dielectric
// models (see water.h). This file must not include Phreeqc.h.

#include "water.h"

#include <cmath>
#include <numbers>
#include <string>

#include <calculisto/iapws/r14.hpp>
#include <calculisto/iapws/r6_inverse.hpp>
#include <calculisto/iapws/r7.hpp>
#include <calculisto/iapws/r8.hpp>
#include <calculisto/hkf/dielectric_constant_sverjensky_2014.hpp>
#include <calculisto/hkf/dielectric_constant_uematsu_1980.hpp>

namespace calculisto::phreeqc::water
{
namespace
{
    namespace iapws = calculisto::thermodynamics::iapws;
    namespace dielectric = calculisto::thermodynamics::dielectric_constant;

    std::string
    at (double T, double P)
    {
        return " (T = " + std::to_string (T - 273.15) + " C, P = "
            + std::to_string (P / 101325.) + " atm)";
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
                "pressure at T = " + std::to_string (T - 273.15) + " C.");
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
                "activity " + std::to_string (aw) + " is not positive.");
        // f(P) = g_l(T, P) + R T ln aw - g_v(T, P) (massic), which decreases
        // with P (df/dP = v_l - v_v < 0) and is R T ln aw < 0 at the
        // saturation pressure of pure water: the root is below it. Newton's
        // method from Raoult's law.
        const double RT = iapws::massic_gas_constant * T;
        double P = aw * pure.pressure;
        double rho_l = pure.liquid_density;
        double rho_v = pure.vapor_density * aw;
        for (int i = 0; i < 100; ++i)
        {
            rho_l = newton_density (T, P, rho_l);
            if (!is_liquid (T, rho_l))
                throw failure_e ("IAPWS-95: no liquid water" + at (T, P)
                    + ": the saturation pressure of the solution (water "
                    "activity " + std::to_string (aw) + ") is beyond the "
                    "limit of the metastable liquid (liquid spinodal).");
            rho_v = newton_density (T, P, rho_v);
            const double f = massic_gibbs (T, rho_l) + RT * std::log (aw)
                - massic_gibbs (T, rho_v);
            const double df = 1. / rho_l - 1. / rho_v;
            const double step = f / df;
            double next = P - step;
            if (next <= 0.)
                next = P / 2.;
            if (std::fabs (next - P) < 1e-12 * P)
                return next;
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
        return iapws::r14::ih::melting_pressure_t (T);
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
    dielectric_uematsu_1980 (double T, double rho, double d_rho_d_p)
    {
        return { dielectric::uematsu_1980::dielectric_constant_dt (rho, T),
            dielectric::uematsu_1980::d_dielectric_constant_d_pressure_at_temperature_dt (
                rho, T, d_rho_d_p) };
    }
} // namespace calculisto::phreeqc::water
