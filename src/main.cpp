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
