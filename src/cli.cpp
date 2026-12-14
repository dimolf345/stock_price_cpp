#include "cli.hpp"
#include <chrono>
#include <stdexcept>
#include <string_view>
#include <string>

// namespace anonimo --> funzioni interne al file
namespace
{
    std::string_view check_next_arg(int &i, int argc, char *argv[], std::string_view flag)
    {
        if (i + 1 >= argc)
        {
            throw std::invalid_argument("Manca il valore per il flag " + std::string(flag));
        }
        ++i;
        const std::string_view next_arg = argv[i];
        if (next_arg.starts_with("--"))
        {
            throw std::invalid_argument("Manca il valore per il flag " + std::string(flag));
        }
        return next_arg;
    }
}

cli::Config cli::parse_args(int argc, char *argv[])
{
    Config config;

    //++i e non i++ perchè è più performante. ++i è molto più efficiente con oggetti complessi
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view current_arg = argv[i];
        if (current_arg == "--ticker")
        {
            config.ticker = std::string(check_next_arg(i, argc, argv, "ticker"));
        }

        else if (current_arg == "--limit")
        {
            config.limit = std::stoi(std::string(check_next_arg(i, argc, argv, "limit")));
        }

        else if (current_arg == "--interval")
        {
            std::string_view string_interval = check_next_arg(i, argc, argv, "interval");
            try
            {
                config.interval = std::chrono::seconds(std::stoi(std::string(string_interval)));
            }
            catch (const std::invalid_argument &e)
            {
                throw std::invalid_argument("Valore di --interval non numerico!");
            }

            if (config.interval < std::chrono::seconds(1))
            {
                throw std::invalid_argument("Valore di --interval deve essere positivo non nullo!");
            }
        }
    }
    if (config.ticker.empty())
    {
        throw std::invalid_argument("Ticker non presente!");
    }
    return config;
}
