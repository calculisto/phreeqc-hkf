// Lifetime of the extension, and the hooks called by PHREEQC (see hooks.h).
//
// Phase 1 of doc/plan.md: only PHREEQC's own models can be selected
// (extension::all_phreeqc is always true), so every hook leaves the
// calculation to PHREEQC. The following phases replace these bodies.

#include "access.h"

namespace calculisto::phreeqc
{
    extension*
    copy (const extension* src)
    {
        return src ? new extension (*src) : nullptr;
    }

    void
    destroy (extension* ext)
    {
        delete ext;
    }

    bool
    calc_rho_0 (Phreeqc&, LDBLE, LDBLE, LDBLE&)
    {
        return false;
    }

    bool
    calc_dielectrics (Phreeqc&, LDBLE, LDBLE, LDBLE&)
    {
        return false;
    }

    bool
    calc_vm (Phreeqc&, LDBLE, LDBLE)
    {
        return false;
    }

    bool
    calc_vm0 (Phreeqc&, const char*, LDBLE, LDBLE, LDBLE, LDBLE&)
    {
        return false;
    }

    bool
    k_calc (Phreeqc&, const CReaction&, LDBLE, LDBLE, LDBLE&)
    {
        return false;
    }

    bool
    k_calc (Phreeqc&, const reaction_temp&, std::size_t, LDBLE, LDBLE, LDBLE&)
    {
        return false;
    }

    bool
    logk_depends_on_pressure (const Phreeqc& p)
    {
        const extension* e = access::ext (p);
        return e && !e->all_phreeqc ();
    }
} // namespace calculisto::phreeqc
