// Access to the members of Phreeqc used by the extension.
//
// Phreeqc declares calculisto::phreeqc::access a friend (Phreeqc.h, marked
// "// calculisto"). Every member of Phreeqc that the extension reads or writes
// goes through this class, so that the dependencies on PHREEQC's internals
// are listed in one place.
//
// Phreeqc.h defines macros (pi, OK, ...): files that include this header must
// not include the calculisto libraries (see water.h).

#pragma once

#include <string>

#include "Phreeqc.h"
#include "Solution.h"
#include "extension.h"

// A reference to member NAME of a Phreeqc instance.
#define CALCULISTO_MEMBER(name)                     \
    static auto&                                    \
    name (Phreeqc& p)                               \
    {                                               \
        return p.name;                              \
    }

namespace calculisto::phreeqc
{
    class access
    {
    public:
        // The extension held by p (null when no CALCULISTO_ keyword was read).
        static extension*&
        ext (Phreeqc& p)
        {
            return p.calculisto_extension;
        }

        static const extension*
        ext (const Phreeqc& p)
        {
            return p.calculisto_extension;
        }

        // Input.

        static int
        get_option (Phreeqc& p, const char** opt_list, int count_opt_list,
            const char** next_char)
        {
            return p.get_option (opt_list, count_opt_list, next_char);
        }

        // Reports an input error and counts it, as PHREEQC's readers do.
        static void
        input_error (Phreeqc& p, const std::string& message)
        {
            p.input_error++;
            p.error_msg (message.c_str (), false);
        }

        // Prints a further line about the error just reported, without
        // counting it again.
        static void
        error_detail (Phreeqc& p, const std::string& message)
        {
            p.error_msg (message.c_str (), false);
        }

        // The current input line, as read (for error messages).
        static const char*
        line_save (const Phreeqc& p)
        {
            return p.line_save;
        }

        // Messages during calculations.

        static void
        warning (Phreeqc& p, const std::string& message)
        {
            p.warning_msg (message.c_str ());
        }

        // Stops the calculation with an error (throws PhreeqcStop).
        static void
        fatal (Phreeqc& p, const std::string& message)
        {
            p.error_msg (message.c_str (), true);
        }

        CALCULISTO_MEMBER (simulation)

        // Forces Phreeqc::k_temp to recompute the water properties and the
        // log K at its next call.
        static void
        invalidate_k_temp (Phreeqc& p)
        {
            p.current_tc = NAN;
        }

        // State of the calculation.
        CALCULISTO_MEMBER (ah2o_x)
        CALCULISTO_MEMBER (tc_x)
        CALCULISTO_MEMBER (tk_x)
        CALCULISTO_MEMBER (mass_water_aq_x)
        CALCULISTO_MEMBER (patm_x)

        static bool
        gas_phase_in (Phreeqc& p)
        {
            return p.use.Get_gas_phase_in ();
        }

        // The pressure of the solution in use (atm), or a negative value if
        // there is none.
        static double
        solution_pressure (Phreeqc& p)
        {
            return p.use.Get_solution_ptr ()
                ? p.use.Get_solution_ptr ()->Get_patm () : -1.;
        }

        // Written by calc_rho_0.
        CALCULISTO_MEMBER (rho_0)
        CALCULISTO_MEMBER (rho_0_sat)
        CALCULISTO_MEMBER (kappa_0)
        CALCULISTO_MEMBER (p_sat)

        // Written by calc_dielectrics.
        CALCULISTO_MEMBER (eps_r)
        CALCULISTO_MEMBER (DH_A)
        CALCULISTO_MEMBER (DH_B)
        CALCULISTO_MEMBER (DH_Av)
        CALCULISTO_MEMBER (A0)
        CALCULISTO_MEMBER (a_llnl)
        CALCULISTO_MEMBER (b_llnl)
        CALCULISTO_MEMBER (ZBrn)
        CALCULISTO_MEMBER (QBrn)
        CALCULISTO_MEMBER (dgdP)
        CALCULISTO_MEMBER (pitzer_model)
        CALCULISTO_MEMBER (sit_model)
        CALCULISTO_MEMBER (aphi)
        CALCULISTO_MEMBER (LOG_10)

        static void
        calc_pitz_param (Phreeqc& p, pitz_param* pz, double TK, double TR)
        {
            p.calc_pitz_param (pz, TK, TR);
        }

        // Species and activity model.
        CALCULISTO_MEMBER (s_h2o)
        CALCULISTO_MEMBER (s_hplus)
        CALCULISTO_MEMBER (s_eminus)
        CALCULISTO_MEMBER (llnl_temp)
        CALCULISTO_MEMBER (use_phreeqc_dha_dhb)

        // Species of the current model, ionic strength.
        CALCULISTO_MEMBER (s_x)
        CALCULISTO_MEMBER (mu_x)
        CALCULISTO_MEMBER (calculating_deriv)

        static species*
        s_search (Phreeqc& p, const char* name)
        {
            return p.s_search (name);
        }

        static phase*
        phase_bsearch (Phreeqc& p, const char* name)
        {
            int j;
            return p.phase_bsearch (name, &j, FALSE);
        }

        // PHREEQC's own calc_vm (its hook is called first, see
        // extension::in_calc_vm).
        static void
        calc_vm (Phreeqc& p, double tc, double pa)
        {
            p.calc_vm (tc, pa);
        }
    };
} // namespace calculisto::phreeqc

#undef CALCULISTO_MEMBER
