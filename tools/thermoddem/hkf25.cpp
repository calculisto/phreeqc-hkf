// Reads lines "name charge A1 A2 A3 A4 C1 C2 Omega DG DH S" (Thermoddem units: J, SUPCRT-scaled x 4.184)
// and prints "name V_cm3_per_mol Cp_J_per_mol_K" at 25 C, 1 bar computed with calculisto::hkf + IAPWS.
#include <calculisto/hkf/eos_h2o_iapws.hpp>
#include <iostream>
#include <sstream>
#include <string>
#include <cstdio>
int main ()
{
    using namespace calculisto::thermodynamics::hkf;
    const double T = 298.15, P = 1e5, cal = 4.184;
    const auto h2o = iapws_eos_t <double> {}.compute_properties_tp (T, P);
    std::string line;
    while (std::getline (std::cin, line))
    {
        std::istringstream in (line);
        std::string name; double z, a1, a2, a3, a4, c1, c2, w, G, H, S;
        in >> name >> z >> a1 >> a2 >> a3 >> a4 >> c1 >> c2 >> w >> G >> H >> S;
        data_aqueous_species_t d {};
        d.name = name;
        d.DG = G / cal; d.DH = H / cal; d.S = S / cal;
        d.a_1 = a1 / cal * 0.1; d.a_2 = a2 / cal * 1e2; d.a_3 = a3 / cal; d.a_4 = a4 / cal * 1e4;
        d.c_1 = c1 / cal; d.c_2 = c2 / cal * 1e4; d.omega = w / cal * 1e5; d.charge = z;
        const auto p = compute_properties (d, T, P, h2o);
        std::printf ("%s %.6f %.6f\n", name.c_str (), p.volume * 1e6, p.isobaric_heat_capacity);
    }
}
