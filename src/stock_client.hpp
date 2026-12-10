#pragma once

#include <chrono>
#include <string>
#include <utility>
namespace stock_client
{
    class StockClient
    {
        std::chrono::seconds timeout{10};
        std::string base_url_;
        std::string user_agent;

    public:
        /**
         * Pattern "pass-by-value + std::move" nel costruttore:
         * `agent` è un parametro locale che verrebbe comunque distrutto a fine costruttore.
         * Senza std::move, `user_agent(agent)` allocherebbe nuova memoria e copierebbe tutti i caratteri.
         * Con std::move(agent) diciamo al compilatore che può "rubare" (spostare) il buffer interno
         * di `agent` direttamente dentro `user_agent` a costo O(1), evitando una copia inutile.
         * Nota: dopo std::move(agent), `agent` non va più usato (è in uno stato valido ma non specificato).
         */
        explicit StockClient(
            std::chrono::seconds req_timeout = std::chrono::seconds{10},
            std::string agent = "Mozilla/5.0") : timeout(req_timeout), user_agent(std::move(agent)) {};

        void set_api_url(std::string &url);
        /**
         * Ottimizzazione degli argomenti.
         * Passando ticker per reference e non per valore, non viene copiata
         * la stringa, ma viene usata già quella esistente. Il prefisso const
         * sull'argomento serve per assicurarsi che la variabile passata per
         * riferimento non venga modificata, rispettando l'immutabilità dell'argomento.
         * Il const a suffisso evita che il metodo modifichi valori della clase
         */

        std::string fetch_data(const std::string &ticker) const;
    };
};