// Properties of water from the IAPWS formulations and the other dielectric
// models (see water.h). This file must not include Phreeqc.h.

#include "water.h"
#include "messages.h"

#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>

#include <calculisto/iapws/r14.hpp>
#include <calculisto/iapws/r6_inverse.hpp>
#include <calculisto/iapws/r8.hpp>
#include <calculisto/h2o/sverjensky_2014.hpp>
#include <calculisto/h2o/johnson_norton_1991.hpp>
#include <calculisto/h2o/uematsu_franck_1980.hpp>
#include <calculisto/root_finding/root_finding.hpp>

    namespace
calculisto::phreeqc::water
{
namespace
{
        namespace
    iapws = calculisto::thermodynamics::h2o::iapws;
        namespace
    h2o = calculisto::thermodynamics::h2o;
        namespace
    root_finding = calculisto::root_finding;

    // Density by Newton's method from the given starting point. Newton's
    // method throws a std::runtime_error where it doesn't converge, or meets
    // a zero derivative.
        double
    newton_density (double T, double P, double guess)
    {
        try
        {
            return iapws::r6_inverse::density_pt (P, T, guess);
        }
        catch (std::runtime_error const&)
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
                    double const
                rho = attempt == 0
                    ? iapws::r6_inverse::density_pt (P, T)
                    : iapws::r6_inverse::density_pt (P, T, guess);
                if (is_vapor (T, rho))
                    return rho;
            }
            catch (std::runtime_error const&)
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

    double const
critical_temperature = iapws::critical_temperature;
    double const
critical_pressure = iapws::critical_pressure;
    double const
critical_density = iapws::critical_density;

    saturation_t
saturation (double T)
{
    try
    {
            auto const
        [p, rho_l, rho_v] = iapws::r6_inverse::saturation_pressure_t (T);
        if (std::isfinite (p) && rho_l > rho_v)
            return { p, rho_l, rho_v };
    }
    catch (std::runtime_error const&)
    {
    }
    throw failure_e ("IAPWS-95: no convergence of the saturation "
        "pressure at T = " + num (T - kelvin) + " C.");
}

    double
density (double T, double P, saturation_t const* sat)
{
        double
    rho;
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
d_density_d_pressure_at_temperature (double T, double rho)
{
    return 1. / iapws::r6::d_pressure_d_density_at_temperature_dt (rho, T);
}

    double
solution_saturation_pressure (double T, double aw, saturation_t const& pure)
{
    if (aw >= 1.)
        return pure.pressure;
    if (!(aw > 0.))
    {
        throw failure_e ("Saturation pressure of the solution: water "
            "activity " + num (aw) + " is not positive.");
    }
    // f(P) = g_l(T, P) + R T ln aw - g_v(T, P) (massic), which decreases with
    // P (df/dP = v_l - v_v < 0) and is R T ln aw < 0 at the saturation
    // pressure of pure water: the root is below it, where the liquid is
    // metastable. Below the liquid spinodal there is no liquid, and close to
    // the critical point the spinodal is close to the saturation pressure:
    // f is NaN there, and at P = 0, where there is no vapor. Newton's method
    // kept in the bracket [0, saturation pressure], from Raoult's law.
        double const
    RT = iapws::massic_gas_constant * T;
        double const
    nan = std::numeric_limits <double>::quiet_NaN ();
    // The densities at the last pressure where there was liquid: the
    // starting points of the next, and the derivative of f there.
        double
    rho_l = pure.liquid_density;
        double
    rho_v = pure.vapor_density * aw;
        auto const
    f = [&] (double P)
    {
        if (P == 0.)
        {
            return nan;
        }
            double
        rho;
        try
        {
            rho = iapws::r6_inverse::density_pt (P, T, rho_l);
        }
        catch (std::runtime_error const&)
        {
            return nan;
        }
        if (!is_liquid (T, rho))
        {
            return nan;
        }
        rho_l = rho;
        rho_v = vapor_density (T, P, rho_v);
        return massic_gibbs (T, rho_l) + RT * std::log (aw)
            - massic_gibbs (T, rho_v);
    };
        auto const
    d_f_d_pressure = [&] (double /* P */)
    {
        return 1. / rho_l - 1. / rho_v;
    };
    try
    {
        return root_finding::bracketed_newton (
              f
            , d_f_d_pressure
            , aw * pure.pressure
            , 0.
            , pure.pressure
        );
    }
    catch (
        root_finding::bracketed_newton_no_sign_change_e <double, double>
            const& x
    ){
        // The bracket shrank onto the liquid spinodal: x's end where f is
        // defined is the lowest pressure where liquid was found.
        throw failure_e ("IAPWS-95: no liquid water"
            + at (T, std::isnan (x.f_a) ? x.b : x.a)
            + ": the saturation pressure of the solution (water "
            "activity " + num (aw) + ") is beyond the limit of the "
            "metastable liquid (liquid spinodal).");
    }
    catch (root_finding::bracketed_newton_undefined_e <double> const& x)
    {
        throw failure_e ("IAPWS-95: no convergence of the saturation pressure "
            "of the solution: no liquid water" + at (T, x.point)
            + ", between pressures where there is.");
    }
    catch (root_finding::bracketed_newton_no_convergence_e <double> const& x)
    {
        throw failure_e ("IAPWS-95: no convergence of the saturation pressure "
            "of the solution" + at (T, x.b) + ".");
    }
}

    double
log_k_h2o_gas (double T, double P, saturation_t const* sat)
{
    // H2O(g) = H2O(l): ln K = (mu_g(T, 1 atm, ideal gas) - mu_l(T, P)) / RT.
    // The ideal-gas Gibbs energy is that of IAPWS-95 without its residual
    // part, at the density of the ideal gas at 1 atm.
        double const
    R = iapws::massic_gas_constant;
        double const
    rho_l = density (T, P, sat);
        double const
    delta_ig = atm / (R * T) / critical_density;
        double const
    tau = critical_temperature / T;
        double const
    g_ig = (1. + iapws::r6::detail::phi_0 (delta_ig, tau)) * R * T;
    return (g_ig - massic_gibbs (T, rho_l)) / (R * T * std::numbers::ln10);
}

    double
melting_pressure_ice_ih (double T)
{
    return iapws::r14::ice_ih::melting_pressure_t (T);
}

    dielectric_t
dielectric_iapws (double T, double rho, double d_rho_d_P_at_T)
{
    return {
          iapws::r8::relative_permittivity_dt (rho, T)
        , iapws::r8::d_relative_permittivity_d_pressure_at_temperature_dt (
              rho
            , T
            , d_rho_d_P_at_T
          )
    };
}

    dielectric_t
dielectric_sverjensky_2014 (double T, double rho, double d_rho_d_P_at_T)
{
    return {
          h2o::sverjensky_2014::relative_permittivity_dt (rho, T)
        , h2o::sverjensky_2014
            ::d_relative_permittivity_d_pressure_at_temperature_dt (
                  rho
                , T
                , d_rho_d_P_at_T
              )
    };
}

    dielectric_t
dielectric_johnson_norton_1991 (double T, double rho, double d_rho_d_P_at_T)
{
    return {
          h2o::johnson_norton_1991::relative_permittivity_dt (rho, T)
        , h2o::johnson_norton_1991
            ::d_relative_permittivity_d_pressure_at_temperature_dt (
                  rho
                , T
                , d_rho_d_P_at_T
              )
    };
}

    dielectric_t
dielectric_uematsu_franck_1980 (double T, double rho, double d_rho_d_P_at_T)
{
    return {
          h2o::uematsu_franck_1980::relative_permittivity_dt (rho, T)
        , h2o::uematsu_franck_1980
            ::d_relative_permittivity_d_pressure_at_temperature_dt (
                  rho
                , T
                , d_rho_d_P_at_T
              )
    };
}
} // namespace calculisto::phreeqc::water
