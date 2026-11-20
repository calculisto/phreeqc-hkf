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
            it = d->species.emplace (name, impl::gv { p.gibbs_energy,
                p.volume }).first;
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
} // namespace calculisto::phreeqc::hkf_logk
