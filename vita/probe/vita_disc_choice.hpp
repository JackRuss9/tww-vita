// 04.22: which disc image to open. Any *.ciso in ux0:data/tww, whatever its name: the only one, or, with several,
// the one called tww.ciso.
#pragma once
#include <cstring>
#include <strings.h>

namespace tww_disc {
struct Choice {
    char only[256] = "";      // the first one found
    char preferred[256] = ""; // tww.ciso, as it is written on the card
    int count = 0;

    void add(const char* name)
    {
        const size_t n = std::strlen(name);
        // Not the "._name" files a Mac leaves on the card.
        if (name[0] == '.' || n < 6 || n >= sizeof only || strcasecmp(name + n - 5, ".ciso") != 0)
            return;
        if (count++ == 0)
            std::strcpy(only, name);
        if (strcasecmp(name, "tww.ciso") == 0)
            std::strcpy(preferred, name);
    }
    // Null: none, or several and none of them is tww.ciso.
    const char* name() const { return preferred[0] ? preferred : count == 1 ? only : nullptr; }
};
} // namespace tww_disc
