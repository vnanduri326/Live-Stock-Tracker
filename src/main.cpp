#include <iostream>
#include <csignal>
#include "tracker.h"
#include "../include/utils/config.h"
#include "../include/utils/logger.h"

using namespace StockTracker;

static Tracker* g_tracker = nullptr;

void onShutdown(int signal) {
    std::cout << "\n";
    Logger::info("Shutdown signal (" + std::to_string(signal) + ")");
    if (g_tracker) g_tracker->stop();
}

int main() {
    // 1. load config — watchlist is now inside cfg ─────────────────────────────
    AppConfig cfg = Config::load();

    // 2. extract just the symbol strings for the polling loop ──────────────────
    std::vector<std::string> symbols;
    for (const auto& entry : cfg.watchlist) {
        symbols.push_back(entry.symbol);
    }

    // 3. validate ──────────────────────────────────────────────────────────────
    if (symbols.empty()) {
        std::cerr << "No symbols in watchlist. Add some to data/watchlist.txt\n";
        return 1;
    }
    if (cfg.apiKey.empty()) {
        std::cerr << "No API key. Add API_KEY=yourkey to .env\n";
        return 1;
    }

    // 4. init logger ───────────────────────────────────────────────────────────
    Logger::init(cfg.logToFile, cfg.logFilePath);
    Logger::info("=== Stock Tracker Starting ===");
    Logger::info("Watching " + std::to_string(symbols.size()) + " symbols");

    // log watchlist with display names
    for (const auto& entry : cfg.watchlist) {
        Logger::info("  " + entry.symbol + " (" + entry.displayName + ")" + (entry.alertAbove > 0 ? "  alert above $" + std::to_string(entry.alertAbove): "") + (entry.alertBelow > 0
                        ? "  alert below $" + std::to_string(entry.alertBelow)
                        : ""));
    }

     HttpClient http (cfg.apiKey, cfg.apiBaseUrl);
    JsonParser parser;
    TerminalUI ui (cfg.colorEnabled, cfg.showVolume, cfg.showDayRange);
    Tracker tracker(cfg, symbols, http, parser, ui);  // clean — no separate watchlist

    g_tracker = &tracker;
    std::signal(SIGINT,  onShutdown);
    std::signal(SIGTERM, onShutdown);

     tracker.run();

     Logger::info("=== Stock Tracker Stopped ===");
    Logger::shutdown();

    return 0;
}