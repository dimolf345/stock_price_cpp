#include "cli.hpp"

#include <exception>
#include <iostream>

/**
 * Configurazione delle dipendenza con vcpkg.json e cmake
 * 1. Vcpkg è un tool open source sviluppato da Microsoft per la gestione delle dipendenze
 * 2. cpr e nlohmann-json sono le librerie per le richieste HTTP
 *
 * Come aggiungere un paccetto
 * 1. vcpkg add port <nome-pacchetto> o aggiungere array "depndencies" a vcpkg.json
 *
 */

int main(int argc, char *argv[])
{
    try
    {
        const auto config = cli::parse_args(argc, argv);
        std::cout << "Monitoraggio di " << config.ticker
                  << " ogni " << config.interval.count() << " secondi\n";
    }
    catch (const std::exception &ex)
    {
        std::cerr << "Errore: " << ex.what() << '\n'
                  << "Uso: stock-price --ticker <SYMBOL> [--interval <SECONDI>]\n";
        return 1;
    }

    return 0;
}