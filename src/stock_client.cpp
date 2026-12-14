#include "stock_client.hpp"
#include <cpr/cpr.h>
#include <stdexcept>
#include <string>
#include <chrono>
#include <utility>
#include <cstdint>           // per std::int64_t
#include <nlohmann/json.hpp> // parser JSON (solo nel .cpp!)

namespace
{
    void handle_error(const cpr::Response &response)
    {
        if (response.error)
        {
            throw std::runtime_error("Errore di rete: " + response.error.message);
        }
        switch (response.status_code)
        {
        case 200:
            return;
        case 401:
        case 403:
            throw std::runtime_error("API key non valida o non autorizzata");
        case 404:
            throw std::runtime_error("Endpoint non trovato!");
        case 429:
            throw std::runtime_error("Rate limit superato!");

        default:
            throw std::runtime_error("Error HTTP: " + std::to_string(response.status_code));
        }
    }

    stock_client::StockQuote parse_response(const std::string &body, std::string_view ticker)
    {
        // Converte la stringa grezza del body HTTP in un oggetto JSON (lancia parse_error se malformato).
        const auto json = nlohmann::json::parse(body);
        stock_client::StockQuote quote;

        // Verifica che esista l'array "results" e contenga almeno un elemento
        // (per un ticker inesistente l'API puo' rispondere HTTP 200 ma con "results" assente/vuoto).
        if (!json.contains("results") || !json["results"].is_array() || json["results"].empty())
        {
            throw std::runtime_error("Nessun dato trovato per il ticker " + std::string(ticker));
        }

        // Usa .at() invece di [] per leggere in modo sicuro: lancia out_of_range se la chiave/indice manca.
        const auto &last_quote = json.at("results").at(0);
        quote.ticker = std::string(ticker);
        quote.price = last_quote.at("close").get<double>();

        // 1. Numero grezzo a 64 bit (int64_t per evitare overflow sui 19 digit in nanosecondi)
        //    wrappato in std::chrono::nanoseconds per dargli un'unita' di misura (nanosecondi dal 1970).
        const auto &raw_timestamp = last_quote.at("window_start").get<std::int64_t>();
        const auto ns = std::chrono::nanoseconds{raw_timestamp};

        // 2. Converti da nanosecondi (1ns) alla risoluzione di system_clock (su Windows: tick da 100ns).
        //    std::chrono vieta conversioni implicite con perdita di precisione, quindi serve duration_cast.
        const auto since_epoch = std::chrono::duration_cast<std::chrono::system_clock::duration>(ns);

        // 3. Costruisci l'istante nel tempo: un `time_point` è semplicemente (1970-01-01 UTC + durata).
        quote.timestamp = std::chrono::system_clock::time_point{since_epoch};

        return quote;
    }
}

stock_client::StockClient::StockClient(
    std::string api_key,
    std::chrono::seconds req_timeout,
    int limit,
    std::string agent) : api_key_(std::move(api_key)), timeout_(req_timeout), limit_(limit), user_agent_(std::move(agent))
{
    if (api_key_.empty())
    {
        throw std::invalid_argument("api key non trovata!");
    }

    if (limit_ < 1)
    {
        throw std::invalid_argument("limit dev'essere >= 1");
    }
};

void stock_client::StockClient::set_api_url(std::string url)
{
    if (url.empty())
    {
        throw std::invalid_argument("api_url non può essere vuoto!");
    }
    base_url_ = std::move(url);
}

stock_client::StockQuote stock_client::StockClient::fetch_data(const std::string &ticker) const
{
    std::string request_url = base_url_ + ticker;

    const cpr::Response response = cpr::Get(
        cpr::Url(request_url),
        cpr::Parameters{
            {"resolution", "1min"},
            {"limit", std::to_string(limit_)},
            {"apiKey", api_key_}},
        cpr::Header{{"User-Agent", user_agent_}},
        cpr::Timeout(timeout_));

    handle_error(response);

    return parse_response(response.text, ticker);
}