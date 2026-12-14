#include "stock_client.hpp"
#include <cpr/cpr.h>
#include <stdexcept>
#include <string>
#include <chrono>
#include <utility>

stock_client::StockClient::StockClient(
    std::string api_key,
    std::chrono::seconds req_timeout,
    std::string agent) : api_key_(std::move(api_key)), timeout_(req_timeout), user_agent_(std::move(agent))
{
    if (api_key.empty())
    {
        throw std::invalid_argument("api key non trovata!");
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

std::string stock_client::StockClient::fetch_data(const std::string &ticker) const
{
    std::string test = "";
    return test;
}