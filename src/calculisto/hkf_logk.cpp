// Standard Gibbs energies from the HKF data (see hkf_logk.h).

#include "hkf_logk.h"

#include <cmath>
#include <optional>
#include <unordered_map>

#include <calculisto/hkf/database_supcrt92_prons.hpp>
#include <calculisto/hkf/eos_h2o_iapws.hpp>
#include <calculisto/iapws/r6.hpp>
#include <calculisto/iapws/r6_inverse.hpp>

namespace calculisto::phreeqc::hkf_logk
{
namespace
{
    namespace hkf = calculisto::thermodynamics::hkf;

    constexpr double joule_per_calorie = 4.184;
    constexpr double atm = 101325.;     // Pa

    // SUPCRT92's water (h2o92d.f, tpset and triple): Helgeson and Kirkham's
    // (1974) values at the triple point, J/g, and SUPCRT92's molar mass
    // (sup92d.f).
    constexpr double supcrt92_S_triple = 3.5144;        // J/g/K
    constexpr double supcrt92_G_triple = -13073.;       // J/g
    constexpr double supcrt92_T_triple = 273.16;        // K
    constexpr double supcrt92_molar_mass = 18.0152;     // g/mol

    hkf::dielectric_model_t
    hkf_model (dielectric model)
    {
        switch (model)
        {
        case dielectric::sverjensky_2014:
            return hkf::dielectric_model_t::sverjensky_2014;
        case dielectric::johnson_norton_1991:
            return hkf::dielectric_model_t::johnson_norton_1991;
        case dielectric::uematsu_franck_1980:
            return hkf::dielectric_model_t::uematsu_franck_1980;
        case dielectric::iapws_r8_97:
            break;
        }
        return hkf::dielectric_model_t::iapws_r8_97;
    }
} // namespace

    const double gas_constant
        = hkf::gas_constant_in_cal_per_mol_per_K * joule_per_calorie;

    struct calculator::impl
    {
        // The equation of state of water, built for one dielectric model
        // (its constructor computes the reference Born functions).
        std::optional<hkf::iapws_eos_t<double>> eos;
        dielectric model = dielectric::iapws_r8_97;

        // Water: G = M (h - T (s + s0)) + c, with h and s from IAPWS-95 (J/kg,
        // J/kg/K, zero for the liquid at the triple point) and s0 (J/kg/K), c
        // (J/mol) and M (kg/mol) from the reference values.
        hkf_data::water_reference reference;
        double M = 0, s0 = 0, c = 0;

        void
        set_reference (const hkf_data::water_reference& r)
        {
            reference = r;
            namespace iapws = calculisto::thermodynamics::iapws;
            if (r.supcrt92)
            {
                M = supcrt92_molar_mass * 1e-3;
                s0 = supcrt92_S_triple * 1e3;
                c = M * (supcrt92_T_triple * s0 + supcrt92_G_triple * 1e3);
                return;
            }
            // G and S at 25 C, 1 bar are those given.
            const double Tr = 298.15, Pr = 1e5;
            const double Dr = iapws::r6_inverse::density_pt (Pr, Tr);
            const double hr = iapws::r6::massic_enthalpy_dt (Dr, Tr);
            const double sr = iapws::r6::massic_entropy_dt (Dr, Tr);
            M = iapws::molar_mass;
            s0 = r.S / M - sr;
            c = r.G - M * hr + Tr * r.S;
        }

        double T = -1, P = -1, rho = -1;
        std::optional<double> water_G;
        std::optional<calculator::nacl_activity_t> nacl;
        std::optional<hkf::properties_h2o_t<double>> h2o;
        std::optional<double> electron;
        // Aqueous species: G (J/mol) and V (m3/mol).
        struct gv
        {
            double G, V;
        };
        std::unordered_map<std::string, gv> species;
        std::unordered_map<std::string, double> phases;

        const hkf::properties_h2o_t<double>&
        water ()
        {
            if (!h2o)
                h2o = eos->compute_properties_dt (rho, T);
            return *h2o;
        }

        void
        clear ()
        {
            h2o.reset ();
            water_G.reset ();
            nacl.reset ();
            electron.reset ();
            species.clear ();
            phases.clear ();
        }
    };

    calculator::calculator () : d (std::make_unique<impl> ())
    {
        d->set_reference ({});
    }
    calculator::~calculator () = default;
    calculator::calculator (const calculator& other)
        : d (std::make_unique<impl> (*other.d)) {}
    calculator&
    calculator::operator= (const calculator& other)
    {
        if (this != &other)
            *d = *other.d;
        return *this;
    }

    void
    calculator::set_state (double T, double P, double rho, dielectric model)
    {
        if (!d->eos || d->model != model)
        {
            d->eos.emplace (hkf_model (model));
            d->model = model;
            d->clear ();
        }
        if (T != d->T || P != d->P || rho != d->rho)
        {
            d->T = T;
            d->P = P;
            d->rho = rho;
            d->clear ();
        }
    }

    void
    calculator::set_water_reference (const hkf_data::water_reference& reference)
    {
        if (reference == d->reference)
            return;
        d->set_reference (reference);
        d->clear ();
    }

    void
    calculator::clear ()
    {
        d->clear ();
    }

    double
    calculator::water ()
    {
        if (!d->water_G)
        {
            namespace iapws = calculisto::thermodynamics::iapws;
            const double h = iapws::r6::massic_enthalpy_dt (d->rho, d->T);
            const double s = iapws::r6::massic_entropy_dt (d->rho, d->T);
            d->water_G = d->M * (h - d->T * (s + d->s0)) + d->c;
        }
        return *d->water_G;
    }

    double
    calculator::electron ()
    {
        if (!d->electron)
        {
            static const auto h2 = hkf::database::supcrt92_prons.get_gas ("HYDROGEN");
            d->electron = hkf::compute_properties (h2, d->T, d->P).gibbs_energy / 2;
        }
        return *d->electron;
    }

    double
    calculator::species (const std::string& name,
        const hkf_data::aqueous_species& data, double charge)
    {
        return species_properties (name, data, charge).first;
    }

    double
    calculator::volume (const std::string& name,
        const hkf_data::aqueous_species& data, double charge)
    {
        return species_properties (name, data, charge).second;
    }

    std::pair<double, double>
    calculator::species_properties (const std::string& name,
        const hkf_data::aqueous_species& data, double charge)
    {
        auto it = d->species.find (name);
        if (it == d->species.end ())
        {
            auto x = data.data;
            x.charge = charge;
            const auto p = hkf::compute_properties (x, d->T, d->P, d->water ());
            double G = p.gibbs_energy, V = p.volume;
            if (data.hydration != 0)
            {
                namespace iapws = calculisto::thermodynamics::iapws;
                G += data.hydration * water ();
                V += data.hydration * iapws::molar_mass / d->rho;
            }
            it = d->species.emplace (name, impl::gv { G, V }).first;
        }
        return { it->second.G, it->second.V };
    }

    double
    calculator::phase (const std::string& name, const hkf_data::phase& data)
    {
        const auto it = d->phases.find (name);
        if (it != d->phases.end ())
            return it->second;
        double G;
        if (const auto* gas = std::get_if<hkf::data_gas_t> (&data.data))
            // From the standard state at 1 bar to 1 atm.
            G = hkf::compute_properties (*gas, d->T, d->P).gibbs_energy
                + gas_constant * d->T * std::log (atm / 1e5);
        else
            G = hkf::compute_properties (
                std::get<hkf::data_mineral_t> (data.data), d->T, d->P)
                .gibbs_energy;
        d->phases.emplace (name, G);
        return G;
    }

    // The activity model of Helgeson, Kirkham and Flowers (1981), revised
    // with the equations of Tanger and Helgeson (1988) by Oelkers and
    // Helgeson (1990, appendix B), for NaCl:
    //
    // - b_γ of NaCl from eq. B-12 (ν = 2):
    //     −b_G = −b_G,ref + b_S,ref (T − Tr) + F (T, P),
    //   where F has the form of the HKF equation for the Gibbs energy, with
    //   the coefficients of Table A-1 and the Born term
    //     â5 {ω (1/ε − 1) − ω_ref (1/ε_ref − 1) + ω_ref Y_ref (T − Tr)},
    //   ω being the Born coefficient of NaCl, ω(Na+) + ω(Cl-), at T and P;
    //   and b_γ = −b_G / (2 (2.303) R T).
    // - å = rₑ(Na+) + rₑ(Cl-), rₑ = rₑ,ref + |z| g.
    //
    // Corrections to the paper (doc/TODO.md, "Activity model of the HKF
    // databases"): eq. B-13 must read b_γ = −b_G / (2 (2.303) R T) (Helgeson
    // et al., 1981, eqs. C-14 to C-17); â4 is 2.0302e4 in Table A-1 (the
    // factor 1e4 is missing); the reference values are b_γ = 0.064 kg/mol
    // (Table A-1 lists it as b_G) and b_S = (b_H − b_G) / Tr with
    // b_H = 470 cal kg mol-2 (Helgeson et al., 1981, Table 9). With them,
    // Table A-2 is reproduced within 0.005 up to 300 °C and 5 kb.
    calculator::nacl_activity_t
    calculator::nacl_activity ()
    {
        if (d->nacl)
            return *d->nacl;
        // cal, kg, mol, K, bar (Oelkers and Helgeson, 1990, Table A-1).
        constexpr double a1 = 0.030056, a2 = -202.55, a3 = -2.9092,
            a4 = 2.0302e4, a5 = -0.206, c1 = -1.50, c2 = 53300.;
        constexpr double R = 1.987, ln10 = 2.303;   // as in the paper
        constexpr double Tr = 298.15, Pr = 1., Theta = 228., Psi = 2600.;
        constexpr double b_gamma_ref = 0.064;       // kg/mol
        constexpr double b_H_ref = 470.;            // cal kg mol-2
        const double b_G_ref = -2 * ln10 * R * Tr * b_gamma_ref;
        const double b_S_ref = (b_H_ref - b_G_ref) / Tr;

        const auto& h2o = d->water ();
        const double T = d->T, P = d->P / 1e5;      // K, bar
        static const auto na = hkf::database::supcrt92_prons.get_aqueous_species ("Na+");
        static const auto cl = hkf::database::supcrt92_prons.get_aqueous_species ("Cl-");
        const auto omega_na =
            std::get<0> (hkf::born_coefficient_and_derivatives (na, h2o));
        const auto omega_cl =
            std::get<0> (hkf::born_coefficient_and_derivatives (cl, h2o));
        const double omega = omega_na + omega_cl;
        const double omega_ref = na.omega + cl.omega;
        const double eps = -1 / h2o.born_z, eps_ref = -1 / h2o.born_z_ref;

        const double lnP = std::log ((Psi + P) / (Psi + Pr));
        const double F =
            - c1 * (T * std::log (T / Tr) - T + Tr)
            + a1 * (P - Pr) + a2 * lnP
            - c2 * ((1 / (T - Theta) - 1 / (Tr - Theta)) * ((Theta - T) / Theta)
                - T / (Theta * Theta) * std::log (Tr * (T - Theta) / (T * (Tr - Theta))))
            + (a3 * (P - Pr) + a4 * lnP) / (T - Theta)
            + a5 * (omega * (1 / eps - 1) - omega_ref * (1 / eps_ref - 1)
                + omega_ref * h2o.born_y_ref * (T - Tr));
        const double minus_b_G = -b_G_ref + b_S_ref * (T - Tr) + F;

        // Effective electrostatic radii (Å): rₑ,ref = z² / (ω_ref / η + z / 3.082).
        constexpr double eta = 0.166027e6;         // Å cal/mol
        const double g = h2o.hkf_g;
        const auto radius = [&] (const hkf::data_aqueous_species_t& s) {
            return s.charge * s.charge / (s.omega / eta + s.charge / 3.082)
                + std::fabs (s.charge) * g;
        };
        d->nacl = nacl_activity_t { minus_b_G / (2 * ln10 * R * T),
            radius (na) + radius (cl) };
        return *d->nacl;
    }
} // namespace calculisto::phreeqc::hkf_logk
