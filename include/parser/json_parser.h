#pragma once

#include <string>
#include <stdexcept>
#include "../models/stock_data.h"
#include "../utils/logger.h"
#include <nlohmann/json.hpp>

namespace StockTracker {

using json = nlohmann::json;

class JsonParser {
public:

    // ── Main entry point ─────────────────────────────────────────────────────
    StockData parseQuote(const std::string& rawJson, const std::string& symbol) {
        Logger::debug("Parsing quote for " + symbol);

        // Step 1 — parse raw string into json object
        json j = parseRaw(rawJson, symbol);

        // Step 2 — validate it has what we need
        validateQuote(j, symbol);

        // Step 3 — extract fields into StockData
        StockData data;
        data.symbol        = symbol;
        data.price         = safeDouble(j, "c", 0.0);   // current price
        data.open          = safeDouble(j, "o", 0.0);   // open
        data.high          = safeDouble(j, "h", 0.0);   // day high
        data.low           = safeDouble(j, "l", 0.0);   // day low
        data.prevClose     = safeDouble(j, "pc", 0.0);  // previous close
        data.change        = safeDouble(j, "d", 0.0);   // change
        data.changePercent = safeDouble(j, "dp", 0.0);  // change percent
        data.volume        = safeLong  (j, "v", 0L);    // volume
        data.lastUpdated   = std::chrono::system_clock::now();

        Logger::debug("Parsed " + symbol + " → $"
                      + std::to_string(data.price));
        return data;
    }

private:

    // ── Step 1: string → json object ─────────────────────────────────────────
    json parseRaw(const std::string& rawJson, const std::string& symbol) {
        if (rawJson.empty()) {
            Logger::error("Empty response body for " + symbol);
            throw std::runtime_error("Empty response for " + symbol);
        }

        try {
            return json::parse(rawJson);
        } catch (const json::parse_error& e) {
            Logger::error("JSON parse error for " + symbol
                          + ": " + e.what());
            throw std::runtime_error("Bad JSON for " + symbol);
        }
    }

    // ── Step 2: check required fields exist ──────────────────────────────────
    void validateQuote(const json& j, const std::string& symbol) {
        // Finnhub returns {"c":0} for invalid symbols — catch that
        if (j.contains("c") && j["c"].get<double>() == 0.0) {
            Logger::warning(symbol + " returned price 0 — invalid symbol?");
        }

        // Check for Finnhub error response
        if (j.contains("error")) {
            std::string err = j["error"].get<std::string>();
            Logger::error("API error for " + symbol + ": " + err);
            throw std::runtime_error("API error: " + err);
        }
    }

    // ── Step 3: safe field extractors ────────────────────────────────────────

    // safely get a double — returns fallback if field missing or wrong type
    double safeDouble(const json& j, const std::string& key, double fallback) {
        if (!j.contains(key)) {
            Logger::warning("Missing field '" + key + "' — using fallback");
            return fallback;
        }
        try {
            return j[key].get<double>();
        } catch (...) {
            Logger::warning("Field '" + key + "' is wrong type — using fallback");
            return fallback;
        }
    }

    // safely get a long — returns fallback if field missing or wrong type
    long safeLong(const json& j, const std::string& key, long fallback) {
        if (!j.contains(key)) {
            Logger::warning("Missing field '" + key + "' — using fallback");
            return fallback;
        }
        try {
            return j[key].get<long>();
        } catch (...) {
            Logger::warning("Field '" + key + "' is wrong type — using fallback");
            return fallback;
        }
    }
};

} // namespace StockTracker