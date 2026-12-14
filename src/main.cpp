#include "cli.hpp"

#include <exception>
#include <iostream>
#include <filesystem>
#include <fstream>

namespace
{
    // `constexpr` indica che il valore è noto a tempo di compilazione (compile-time).
    // `std::string_view` è una vista non-proprietaria (zero allocazioni sull'heap).
    constexpr std::string_view whitespaces = "\t\r\n";

    /**
     * Rimuove i caratteri di spaziatura all'inizio e alla fine della stringa.
     * - `find_first_not_of`: indice del primo carattere NON presente in `whitespaces`
     *   (restituisce `std::string::npos` se la stringa è vuota o contiene solo spazi).
     * - `find_last_not_of`: indice dell'ultimo carattere NON presente in `whitespaces`.
     * - `substr(pos, count)`: in C++ il 2° parametro è la LUNGHEZZA (non l'indice finale),
     *   quindi per includere sia `start` che `end` servono `end - start + 1` caratteri.
     */
    std::string trim(std::string raw)
    {
        const auto start = raw.find_first_not_of(whitespaces);
        if (start == std::string::npos)
        {
            throw std::runtime_error("File contenente stringa vuota!");
        }

        const auto end = raw.find_last_not_of(whitespaces);
        return raw.substr(start, end - start + 1);
    }

    /**
     * Legge l'API key dalla prima riga di un file di testo.
     * - `const std::filesystem::path &`: tipo standard C++17 per percorsi multipiattaforma
     *   (passato per riferimento costante; il default "api_key.txt" è risolto rispetto
     *   alla working directory da cui viene lanciato l'eseguibile, NON rispetto a src/main.cpp).
     * - `std::ifstream` (da <fstream>): apre il file in lettura e segue il principio RAII:
     *   quando `file` esce dallo scope (anche se viene lanciata un'eccezione), il distruttore
     *   chiude automaticamente il file senza dover chiamare `file.close()`.
     * - `std::getline(file, file_content)`: legge solo fino al primo '\n' (o EOF) e
     *   restituisce uno stream valutabile come false se la lettura fallisce (es. file vuoto).
     */
    std::string read_api_key(const std::filesystem::path &file_path = "api_key.txt")
    {
        std::ifstream file{file_path};
        std::string file_content;
        if (!file.is_open())
        {
            throw std::runtime_error("Errore nell'apertura del file!");
        }

        if (!std::getline(file, file_content))
        {
            throw std::runtime_error("Il file dell'api_key è vuoto!");
        }
        return trim(file_content);
    }
}

int main(int argc, char *argv[])
{
    try
    {
        const std::string api_key = read_api_key();
        const auto config = cli::parse_args(argc, argv);
        std::cout << "Monitoraggio di " << config.ticker
                  << " ogni " << config.interval.count() << " secondi\n"
                  << std::endl
                  << "con limit " << config.limit;
    }
    catch (const std::exception &ex)
    {
        std::cerr << "Errore: " << ex.what() << '\n'
                  << "Uso: stock-price --ticker <SYMBOL> [--interval <SECONDI>]\n";
        return 1;
    }

    return 0;
}
/**
 * Configurazione delle dipendenze con vcpkg e CMake
 *
 * Cos'è vcpkg:
 * - vcpkg è un package manager open source di Microsoft per librerie C/C++.
 * - In "manifest mode" legge l'elenco delle dipendenze da `vcpkg.json` (e le versioni
 *   da `vcpkg-configuration.json`) e le scarica/compila automaticamente dentro `out/build/.../vcpkg_installed`.
 * - In questo progetto usiamo:
 *     - `cpr`: client HTTP/HTTPS moderno (basato su libcurl).
 *     - `nlohmann-json`: libreria per il parsing e la serializzazione JSON.
 *
 * Come aggiungere una nuova dipendenza passo passo:
 * 1. Dichiarala nel manifest (`vcpkg.json`):
 *    esegui `vcpkg add port <nome-pacchetto>` oppure aggiungilo all'array `"dependencies"` in `vcpkg.json`.
 * 2. Collega vcpkg a CMake (una volta sola per progetto):
 *    in `CMakePresets.json`, dentro `cacheVariables`, imposta:
 *    `"CMAKE_TOOLCHAIN_FILE": "$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"`
 *    Questo fa sì che CMake invochi automaticamente vcpkg in fase di Configure.
 * 3. Trova e collega la libreria al tuo eseguibile in `CMakeLists.txt`:
 *    - `find_package(<nome_cmake> CONFIG REQUIRED)` -> localizza i file `.cmake` installati da vcpkg
 *      (nota: il nome CMake può differire dal nome vcpkg, es. `nlohmann-json` -> `nlohmann_json`).
 *    - `target_link_libraries(stock-price PRIVATE <target>)` -> in un colpo solo aggiunge al target:
 *        * i percorsi degli header (`#include <...>`),
 *        * i file `.lib` per il linker e la copia automatica delle `.dll` accanto all'eseguibile.
 * 4. Riconfigura e compila:
 *    - Configure: `cmake --preset x64-debug` (usa `--fresh` o "CMake: Delete Cache and Reconfigure"
 *      se hai appena aggiunto/cambiato `CMAKE_TOOLCHAIN_FILE`).
 *    - Build: `cmake --build out/build/x64-debug`.
 * 5. Includi gli header nel tuo codice C++ (es. `#include <cpr/cpr.h>`, `#include <nlohmann/json.hpp>`).
 */
