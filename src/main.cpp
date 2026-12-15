#include "cli.hpp"
#include "stock_client.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <atomic>
#include <thread>
#include <csignal>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
    // `constexpr` indica che il valore è noto a tempo di compilazione (compile-time).
    // `std::string_view` è una vista non-proprietaria (zero allocazioni sull'heap).
    constexpr std::string_view whitespaces = "\t\r\n";

    // Flag globale atomico per coordinare l'uscita pulita del loop su Ctrl+C (SIGINT):
    // - `std::atomic<bool>` evita che il compilatore ottimizzi `while (g_running)` in un loop infinito,
    // - garantisce letture/scritture thread-safe (su Windows i signal handler girano su un thread separato).
    std::atomic<bool> g_running{true};

    /**
     * Signal handler registrato con `std::signal(SIGINT, handle_signal)`.
     * Quando l'utente preme Ctrl+C, il SO invoca questa callback invece di terminare subito il processo.
     * Regola di sicurezza: dentro un signal handler NON si fa I/O (std::cout) ne' allocazioni o throw;
     * si imposta solo il flag atomico, lasciando al loop in `main()` l'uscita ordinata (eseguendo i distruttori RAII).
     */
    void handle_signal(int)
    {
        g_running = false;
    }

    /**
     * Formatta e stampa una quotazione con data/orario italiano e prezzo a 2 decimali (C++20).
     * - `std::chrono::floor<std::chrono::seconds>`: tronca le frazioni di secondo dal timestamp.
     * - `std::chrono::zoned_time(locate_zone("Europe/Rome"), ...)`: converte il timestamp UTC
     *   nel fuso orario italiano (CET/CEST), indipendentemente dal fuso del sistema operativo.
     * - `std::format` (<format>): formattazione type-safe stile Python (`{:%Y-%m-%d %H:%M:%S %z}`, `{:.2f}`).
     * - `std::endl`: oltre ad andare a capo forza il flush del buffer, utile prima di andare in sleep.
     */
    void print_quote(const stock_client::StockQuote &quote)
    {
        const auto rome_time = std::chrono::zoned_time{
            std::chrono::locate_zone("Europe/Rome"),
            std::chrono::floor<std::chrono::seconds>(quote.timestamp)};

        const std::string quote_string = std::format(
            "[{:%Y-%m-%d %H:%M:%S %z}] {} | Prezzo: {:.2f}",
            rome_time, quote.ticker, quote.price);
        std::cout << quote_string << std::endl;
    }

    /**
     * Attende per `duration` restando reattiva a Ctrl+C (si interrompe entro ~200ms).
     * - Usa `std::chrono::steady_clock` (cronometro monotono che non salta mai indietro,
     *   a differenza di `system_clock` che puo' cambiare con ora legale o sincronizzazione NTP).
     * - Dorme a piccoli passi di 200ms (`std::this_thread::sleep_for`) ricontrollando `g_running`
     *   in modo da uscire quasi subito quando arriva SIGINT senza consumare CPU.
     */
    void sleep_interruptibile(std::chrono::seconds duration)
    {
        const auto deadline = std::chrono::steady_clock::now() + duration;

        while (g_running && std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds{200});
        }
    }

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
    std::signal(SIGINT, handle_signal);
    try
    {
        const cli::Config config = cli::parse_args(argc, argv);
        const stock_client::StockClient client{read_api_key(), config.limit};
        while (g_running)
        {
            const auto quote = client.fetch_data(config.ticker);
            print_quote(quote);
            sleep_interruptibile(config.interval);
        }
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
