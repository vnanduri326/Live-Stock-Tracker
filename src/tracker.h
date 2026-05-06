#pragma once

#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#include "../include/models/stock_data.h"
#include "../include/utils/config.h"
#include "../include/utils/logger.h"
#include "../include/http/http_client.h"
#include "../include/parser/json_parser.h"
#include "../include/display/terminal_ui.h"

namespace StockTracker {

class Tracker {
public:

    // ── Constructor — no separate watchlist needed, it's inside cfg ───────────
    Tracker(const AppConfig& cfg,const std::vector<std::string>& symbols, HttpClient& http, JsonParser& parser, TerminalUI& ui) : cfg_(cfg), symbols_(symbols), http_(http), parser_(parser), ui_(ui), running_(false) {}
    void run();
    void stop();

private:

    StockData fetchOne(const std::string& symbol);
    std::vector<StockData> fetchAll();
    void checkAlerts(const StockData& data);
    void logPrices(const std::vector<StockData>& stocks);

    AppConfig cfg_;       // ← watchlist lives here now
    std::vector<std::string> symbols_;
    HttpClient& http_;
    JsonParser& parser_;
    TerminalUI& ui_;
    std::atomic<bool> running_;
    std::mutex dataMutex_;
    std::vector<StockData> latestData_;
};

} // namespace StockTracker