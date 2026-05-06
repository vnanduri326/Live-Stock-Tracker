#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
#include <stdexcept>
#include <unordered_map>
#include "models/stock_data.h"  // needed for WatchlistEntry

namespace StockTracker {


struct AppConfig {
    std::string apiKey;
    std::string apiBaseUrl;

    int  refreshIntervalSeconds;
    int  maxSymbols;

    bool showVolume;
    bool showDayRange;
    bool colorEnabled;

    bool alertsEnabled;

    bool logToFile;
    std::string logFilePath;

    std::vector<WatchlistEntry> watchlist;  
};


class Config {
public:

    // ── Load everything — call once in main.cpp ───────────────────────────────
    static AppConfig load(const std::string& envPath = ".env",const std::string& watchlistPath = "data/watchlist.txt") {
        AppConfig cfg = defaults();
        loadEnv(envPath, cfg);
        cfg.watchlist = loadWatchlistEntries(watchlistPath); 
        return cfg;
    }

    // ── Load just the symbol strings (used by Tracker for polling loop) ───────
    static std::vector<std::string> loadWatchlist(const std::string& path = "data/watchlist.txt") {
        std::vector<std::string> symbols;
        std::ifstream file(path);

        if (!file.is_open()) {
            std::cerr << "[Config] Warning: could not open watchlist at "
                      << path << ". Using defaults.\n";
            return {"AAPL", "MSFT", "GOOGL"};
        }

        std::string line;
        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            // support both plain symbol and extended format
            std::string symbol = line.substr(0, line.find(','));
            toUpper(symbol);
            symbols.push_back(symbol);
        }

        return symbols;
    }

    // ── Load full WatchlistEntry objects ──────────────────────────────────────
    static std::vector<WatchlistEntry> loadWatchlistEntries(
            const std::string& path = "data/watchlist.txt") {

        std::vector<WatchlistEntry> entries;
        std::ifstream file(path);

        if (!file.is_open()) {
            std::cerr << "[Config] Warning: could not open watchlist at " << path << ". Using defaults.\n";
            // return safe defaults
            entries.push_back({"AAPL",  "Apple Inc.",  0.0, 0.0});
            entries.push_back({"MSFT",  "Microsoft",   0.0, 0.0});
            entries.push_back({"GOOGL", "Alphabet",    0.0, 0.0});
            return entries;
        }

        std::string line;
        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            WatchlistEntry entry = parseLine(line);
            entries.push_back(entry);
        }

        return entries;
    }

private:

    // ── Parse one line from watchlist.txt ─────────────────────────────────────
    //
    // Supports two formats:
    //
    //   Simple:   "AAPL"
    //   Extended: "AAPL,Apple Inc.,200.00,150.00"
    //              │    │           │      └── alertBelow
    //              │    │           └───────── alertAbove
    //              │    └───────────────────── displayName
    //              └────────────────────────── symbol
    //
    static WatchlistEntry parseLine(const std::string& line) {
        WatchlistEntry entry;
        entry.alertAbove = 0.0;
        entry.alertBelow = 0.0;

        std::vector<std::string> parts = split(line, ',');

        // symbol — always required
        entry.symbol = trim(parts[0]);
        toUpper(entry.symbol);

        // displayName — optional
        if (parts.size() >= 2 && !trim(parts[1]).empty()) {
            entry.displayName = trim(parts[1]);
        } else {
            entry.displayName = entry.symbol;  // fallback to symbol
        }

        // alertAbove — optional
        if (parts.size() >= 3 && !trim(parts[2]).empty()) {
            try {
                entry.alertAbove = std::stod(trim(parts[2]));
            } catch (...) {
                std::cerr << "[Config] Warning: bad alertAbove for "
                          << entry.symbol << "\n";
            }
        }

        // alertBelow — optional
        if (parts.size() >= 4 && !trim(parts[3]).empty()) {
            try {
                entry.alertBelow = std::stod(trim(parts[3]));
            } catch (...) {
                std::cerr << "[Config] Warning: bad alertBelow for "
                          << entry.symbol << "\n";
            }
        }

        return entry;
    }

    // ── Sensible defaults ─────────────────────────────────────────────────────
    static AppConfig defaults() {
        AppConfig cfg;
        cfg.apiKey                 = "";
        cfg.apiBaseUrl             = "https://finnhub.io/api/v1";
        cfg.refreshIntervalSeconds = 10;
        cfg.maxSymbols             = 20;
        cfg.showVolume             = true;
        cfg.showDayRange           = true;
        cfg.colorEnabled           = true;
        cfg.alertsEnabled          = false;
        cfg.logToFile              = false;
        cfg.logFilePath            = "logs/prices.log";
        cfg.watchlist              = {};  //starts empty
        return cfg;
    }

    // ── Parse .env file ───────────────────────────────────────────────────────
    static void loadEnv(const std::string& path, AppConfig& cfg) {
        std::ifstream file(path);

        if (!file.is_open()) {
            std::cerr << "[Config] Warning: .env not found at "
                      << path << ". API key will be empty.\n";
            return;
        }

        std::unordered_map<std::string, std::string> env;
        std::string line;

        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            auto eq = line.find('=');
            if (eq == std::string::npos) continue;

            std::string key   = trim(line.substr(0, eq));
            std::string value = trim(line.substr(eq + 1));
            env[key] = value;
        }

        // map keys → AppConfig fields
        if (env.count("API_KEY")){
            cfg.apiKey = env["API_KEY"];}
        if (env.count("API_BASE_URL")){
            cfg.apiBaseUrl = env["API_BASE_URL"];}
        if (env.count("REFRESH_INTERVAL")){ 
            cfg.refreshIntervalSeconds = std::stoi(env["REFRESH_INTERVAL"]);}
        if (env.count("MAX_SYMBOLS")){      
            cfg.maxSymbols = std::stoi(env["MAX_SYMBOLS"]);}
        if (env.count("SHOW_VOLUME")){      
            cfg.showVolume = (env["SHOW_VOLUME"]   == "true");}
        if (env.count("SHOW_DAY_RANGE")){   
            cfg.showDayRange = (env["SHOW_DAY_RANGE"] == "true");}
        if (env.count("COLOR_ENABLED")){    
            cfg.colorEnabled = (env["COLOR_ENABLED"] == "true");}
        if (env.count("ALERTS_ENABLED")){   
            cfg.alertsEnabled = (env["ALERTS_ENABLED"] == "true");}
        if (env.count("LOG_TO_FILE")){      
            cfg.logToFile = (env["LOG_TO_FILE"]   == "true");}
        if (env.count("LOG_FILE_PATH")){    
            cfg.logFilePath = env["LOG_FILE_PATH"];}

        if (cfg.apiKey.empty()) {
            std::cerr << "[Config] Warning: API_KEY is not set in .env\n";
        }
    }

    // ── String helpers ────────────────────────────────────────────────────────
    static std::string trim(const std::string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        size_t end   = s.find_last_not_of(" \t\r\n");
        return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
    }

    static void toUpper(std::string& s) {
        for (char& c : s) c = static_cast<char>(toupper(c));
    }

    static std::vector<std::string> split(const std::string& s, char delim) {
        std::vector<std::string> parts;
        std::stringstream ss(s);
        std::string part;
        while (std::getline(ss, part, delim)) {
            parts.push_back(part);
        }
        return parts;
    }
};

} // namespace StockTracker