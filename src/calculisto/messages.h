// Units and numbers in messages, shared by the files that include Phreeqc.h
// and those that must not (see water.h): this header includes neither
// Phreeqc.h nor the calculisto libraries.

#pragma once

#include <cstdio>
#include <string>

namespace calculisto::phreeqc
{
    constexpr double atm = 101325.;     // Pa
    constexpr double kelvin = 273.15;   // K at 0 C

    // A number for a message.
    inline std::string
    num (double x)
    {
        char buffer[32];
        std::snprintf (buffer, sizeof buffer, "%.6g", x);
        return buffer;
    }

    // " (T = ... C, P = ... atm)", from T in K and P in Pa.
    inline std::string
    at (double T, double P)
    {
        return " (T = " + num (T - kelvin) + " C, P = " + num (P / atm)
            + " atm)";
    }
} // namespace calculisto::phreeqc
