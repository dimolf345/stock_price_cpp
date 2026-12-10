#include "stock_client.hpp"
#include <cpr/cpr.h>
#include <stdexcept>

void stock_client::StockClient::set_api_url(std::string &url)
{
    if (url.empty())
    {
        throw new std::invalid_argument("api_url non può essere vuoto!");
    }
    base_url_ = std::move(url);
}

std::string stock_client::StockClient::fetch_data(const std::string &ticker) const
{
    std::string test = "";
    return test;
}