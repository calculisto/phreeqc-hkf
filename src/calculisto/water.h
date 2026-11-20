// Properties of water from the IAPWS formulations and the other dielectric
// models (doc/plan.md, "IAPWS water").
//
// This interface does not depend on PHREEQC: water.cpp includes the calculisto
// libraries but not Phreeqc.h (whose macros, such as pi, would clash with
// them). SI units throughout: K, Pa, kg/m3.
//
// Failures (no convergence, no liquid branch) are reported by throwing
// calculisto::phreeqc::water::failure_e, whose message is meant for the user.

#pragma once

#include <stdexcept>
#include <string>

namespace calculisto::phreeqc::water
{
    struct failure_e : std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };

    // Constants of IAPWS-95.
    extern const double critical_temperature;   // K
    extern const double critical_pressure;      // Pa
    extern const double critical_density;       // kg/m3

    // Liquid-vapor saturation of pure water at T < critical_temperature
    // (IAPWS-95, equality of the Gibbs energies).
    struct saturation_t
    {
        double pressure;            // Pa
        double liquid_density;      // kg/m3
        double vapor_density;       // kg/m3
    };
    saturation_t saturation (double T);

    // Saturation pressure of a solution whose water activity is aw (0 < aw
    // <= 1): the pressure at which the chemical potential of water in the
    // solution, mu_l(T, P) + RT ln aw, equals that of the vapor, mu_v(T, P).
    // Below the saturation pressure of pure water, mu_l is that of
    // metastable liquid water. Throws if the liquid branch does not reach
    // that pressure (beyond the liquid spinodal).
    double solution_saturation_pressure (double T, double aw,
        const saturation_t& pure);

    // Density of liquid water at T and P (IAPWS-95). Below the saturation
    // pressure of pure water (sat, T < critical_temperature), the metastable
    // liquid is followed; throws if it does not exist. Above the critical
    // temperature, the density of the supercritical fluid.
    double density (double T, double P, const saturation_t* sat);

    // d(density)/dP at constant T, kg/m3/Pa.
    double d_density_d_pressure (double T, double rho);

    // Log K of the reaction H2O(g) = H2O(l) at T and P: the liquid at T and P,
    // the gas in its ideal-gas standard state at T and 1 atm.
    double log_k_h2o_gas (double T, double P, const saturation_t* sat);

    // Melting pressure of ice Ih (IAPWS R14-08), for 251.165 K <= T <= 273.16 K.
    double melting_pressure_ice_ih (double T);

    // Relative dielectric constant and its pressure derivative (1/Pa) at
    // density rho and T, given d(rho)/dP.
    struct dielectric_t
    {
        double eps;
        double d_eps_d_pressure;
    };
    dielectric_t dielectric_iapws (double T, double rho, double d_rho_d_p);
    dielectric_t dielectric_sverjensky_2014 (double T, double rho,
        double d_rho_d_p);
    dielectric_t dielectric_johnson_norton_1991 (double T, double rho,
        double d_rho_d_p);
    dielectric_t dielectric_uematsu_franck_1980 (double T, double rho,
        double d_rho_d_p);
} // namespace calculisto::phreeqc::water
