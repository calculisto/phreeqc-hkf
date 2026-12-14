// The extension's failures, and the units and numbers in their messages,
// shared by the files that include Phreeqc.h and those that must not (see
// water.h): this header includes neither Phreeqc.h nor the calculisto
// libraries.

#pragma once

#include <cstdio>
#include <stdexcept>
#include <string>

    namespace
calculisto::phreeqc
{
// A failure of the extension (no convergence, no liquid branch, invalid HKF
// data, ...), whose message is meant for the user.
    struct
failure_e : std::runtime_error
{
        using
    std::runtime_error::runtime_error;
};

    inline constexpr double
atm = 101325.;     // Pa
    inline constexpr double
kelvin = 273.15;   // K at 0 C

// A number for a message.
    inline std::string
num (double x)
{
        char
    buffer[32];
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
