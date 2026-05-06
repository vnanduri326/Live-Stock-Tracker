#include "tracker.h"

namespace StockTracker {

void Tracker::run() {
    running_ = true;
    Logger::info("Tracker started — watching "
                 + std::to_string(symbols_.size()) + " symbols");

    while (running_) {
        std::vector<StockData> stocks = fetchAll();

        if (!stocks.empty()) {
            {
                std::lock_guard<std::mutex> lock(dataMutex_);
                latestData_ = stocks;
            }

            ui_.render(stocks);

            for (const auto& s : stocks) checkAlerts(s);

            if (cfg_.logToFile) logPrices(stocks);
        }

        for (int i = 0; i < cfg_.refreshIntervalSeconds && running_; ++i) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }

    Logger::info("Tracker stopped cleanly");
}

void Tracker::stop() {
    running_ = false;
    Logger::info("Stop signal received");
}

StockData Tracker::fetchOne(const std::string& symbol) {
    HttpResponse res = http_.fetchQuote(symbol);

    if (!res.success) {
        Logger::warning("Failed to fetch " + symbol
                        + " (HTTP " + std::to_string(res.statusCode) + ")");
        StockData empty;
        empty.symbol = symbol;
        empty.price  = 0.0;
        return empty;
    }

    return parser_.parseQuote(res.body, symbol);
}

std::vector<StockData> Tracker::fetchAll() {
    std::vector<StockData> results;
    results.reserve(symbols_.size());

    for (const auto& symbol : symbols_) {
        if (!running_) break;

        try {
            StockData data = fetchOne(symbol);
            results.push_back(data);
        } catch (const std::exception& e) {
            Logger::error("Exception fetching " + symbol
                          + ": " + e.what());
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }

    return results;
}

void Tracker::checkAlerts(const StockData& data) {
    if (!cfg_.alertsEnabled) return;

    // cfg_.watchlist now exists ✅
    for (const auto& entry : cfg_.watchlist) {
        if (entry.symbol != data.symbol) continue;

        if (entry.alertAbove > 0.0 && data.price >= entry.alertAbove) {
            ui_.showAlert(data.symbol, data.price,
                          "above target $"
                          + std::to_string(entry.alertAbove));
        }

        if (entry.alertBelow > 0.0 && data.price <= entry.alertBelow) {
            ui_.showAlert(data.symbol, data.price,
                          "below target $"
                          + std::to_string(entry.alertBelow));
        }
    }
}

void Tracker::logPrices(const std::vector<StockData>& stocks) {
    for (const auto& s : stocks) {
        Logger::logPrice(s.symbol, s.price, s.changePercent);
    }
}

} // namespace StockTracker