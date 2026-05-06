#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>
#include "../models/stock_data.h"
#include "../utils/logger.h"

namespace StockTracker {
class TerminalUI {
public:
//constructor
    TerminalUI(bool colorEnabled = true, bool showVolume   = true, bool showDayRange = true) : colorEnabled_(colorEnabled), showVolume_(showVolume), showDayRange_(showDayRange) {
        Logger::info("TerminalUI initialized");
    }

    void render(const std::vector<StockData>& stocks) {
        clearScreen();
        drawHeader();
        drawColumnHeaders();
        drawDivider();

        for (const auto& stock : stocks) {
            drawRow(stock);
        }

        drawDivider();
        drawFooter(stocks.size());
    }

    void showAlert(const std::string& symbol, double price, const std::string& message) {
        std::cout << colorize("⚡ ALERT: " + symbol + " $" + formatPrice(price) + " — " + message, Color::YELLOW) << "\n";
    }

    // ── Error message ────────────────────────────────────────────────────────
    void showError(const std::string& message) {
        std::cout << colorize("✖ ERROR: " + message, Color::RED) << "\n";
    }

private:

    // ── Color palette ────────────────────────────────────────────────────────
    enum class Color {
        RED, GREEN, YELLOW, GREY, WHITE, BOLD, RESET
    };

    // ── State ────────────────────────────────────────────────────────────────
    bool colorEnabled_;
    bool showVolume_;
    bool showDayRange_;

    // ── Screen control ───────────────────────────────────────────────────────
    void clearScreen() const {
        std::cout << "\033[2J\033[H";   // clear screen + move cursor to top
        std::cout.flush();
    }

    // ── Header ───────────────────────────────────────────────────────────────
    void drawHeader() const {
        std::string title = "  📈 Live Stock Tracker";
        std::string time  = "  " + currentTime();
        std::cout << "\n" << colorize(title, Color::BOLD) << "\n" << colorize(time,  Color::GREY)  << "\n\n";
    }

    // ── Column headers ───────────────────────────────────────────────────────
    void drawColumnHeaders() const {
        std::ostringstream oss;
        oss << std::left << "  " << std::setw(8)  << "Symbol" << std::right << std::setw(10) << "Price" << std::setw(10) << "Change" << std::setw(10) << "CHNG %";
        if (showVolume_){   
            oss << std::setw(14) << "Volume";}
        if (showDayRange_){ 
            oss << std::setw(22) << "Day Range";}

        std::cout << colorize(oss.str(), Color::GREY) << "\n";
    }

    // ── Divider line ─────────────────────────────────────────────────────────
    void drawDivider() const {
        int width = 40 + (showVolume_   ? 14 : 0) + (showDayRange_ ? 22 : 0);
        std::cout << colorize("  " + std::string(width, '-'), Color::GREY) << "\n";
    }

    // ── One stock row ─────────────────────────────────────────────────────────
    void drawRow(const StockData& s) const {
        bool   isUp  = s.change >= 0;
        Color  color = isUp ? Color::GREEN : Color::RED;
        std::string arrow = isUp ? "▲" : "▼";

        std::ostringstream oss;
        oss << "  " << std::left  << std::setw(8)  << s.symbol << std::right << std::setw(10) << formatPrice(s.price) << std::setw(10) << formatChange(s.change) << std::setw(9)  << formatPercent(s.changePercent) << " " << arrow;

        if (showVolume_) {
            oss << std::setw(13) << formatVolume(s.volume);
        }

        if (showDayRange_) {
            oss << "  " << formatPrice(s.low) << " – " << formatPrice(s.high);
        }

        std::cout << colorize(oss.str(), color) << "\n";
    }

    // ── Footer ────────────────────────────────────────────────────────────────
    void drawFooter(size_t symbolCount) const {
        std::cout << "\n"
                  << colorize("  Tracking " + std::to_string(symbolCount)
                  + " symbols  •  refreshes every 10s  •  Ctrl+C to exit",
                  Color::GREY) << "\n\n";
    }

    // ── Formatters ────────────────────────────────────────────────────────────

    // price → "189.50"
    std::string formatPrice(double price) const {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << price;
        return oss.str();
    }

    // change → "+2.30" or "-1.50"
    std::string formatChange(double change) const {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        if (change >= 0){ 
            oss << "+";}
        oss << change;
        return oss.str();
    }

    // percent → "+1.23%" or "-0.80%"
    std::string formatPercent(double pct) const {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        if (pct >= 0) {
            oss << "+";}
        oss << pct << "%";
        return oss.str();
    }

    // volume → "54.2M" or "843.1K"
    std::string formatVolume(long volume) const {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(1);
        if      (volume >= 1'000'000) {
            oss << (volume / 1'000'000.0) << "M";
        }
        else if (volume >= 1'000) {
            oss << (volume / 1'000.0) << "K";
        }
        else {
            oss << volume;
        }
        return oss.str();
    }

    // ── ANSI colorizer ────────────────────────────────────────────────────────
    std::string colorize(const std::string& text, Color color) const {
        if (!colorEnabled_) {
            return text;}   // respect user setting

        std::string code;
        switch (color) {
            case Color::RED:    code = "\033[31m"; break;
            case Color::GREEN:  code = "\033[32m"; break;
            case Color::YELLOW: code = "\033[33m"; break;
            case Color::GREY:   code = "\033[90m"; break;
            case Color::WHITE:  code = "\033[37m"; break;
            case Color::BOLD:   code = "\033[1m";  break;
            case Color::RESET:  code = "\033[0m";  break;
        }
        return code + text + "\033[0m";  // apply + always reset after
    }

    // ── Current time string ───────────────────────────────────────────────────
    std::string currentTime() const {
        auto now  = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::ostringstream oss;
        oss << std::put_time(std::localtime(&time), "%I:%M:%S %p");
        return oss.str();
    }
};

} // namespace StockTracker