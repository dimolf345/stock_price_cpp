#pragma once

#include <string>
#include <chrono>

namespace cli
{
    // Nota: i campi della struct NON sono marcati `const` per evitare di disabilitare
    // l'assegnazione (`=`) e la move semantics (es. spostamento di std::string).
    // In C++ l'immutabilità si ottiene rendendo `const` l'istanza o il riferimento
    // (es. `const Config config` o `const Config&`), perché `const` è transitivo sui campi.
    struct Config
    {
        std::string ticker;
        std::chrono::seconds interval{60};
        int limit{1};
    };

    Config parse_args(int argc, char *argv[]);
}
