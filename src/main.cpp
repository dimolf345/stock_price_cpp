#include "cli.hpp"

#include <exception>
#include <iostream>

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