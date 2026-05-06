#pragma once
#include <string>
#include <fstream>
#include <iostream>
#include <sstream>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <ctime>

namespace StockTracker {

// ─── Log Levels ──────────────────────────────────────────────────────────────

enum class LogLevel {
    DEBUG,    // detailed dev info  (not shown in release)
    INFO,     // general events     (app started, data fetched)
    WARNING,  // non-fatal issues   (missing field, slow response)
    ERROR     // serious failures   (API down, file not found)
};

// ─── Logger ──────────────────────────────────────────────────────────────────

class Logger {
public:

    // ── Setup (call once in main.cpp) ────────────────────────────────────────
    static void init(bool logToFile = false,const std::string& filePath = "logs/prices.log",LogLevel minLevel = LogLevel::INFO) {
        instance().logToFile_ = logToFile;
        instance().minLevel_  = minLevel;

        if (logToFile) {
            instance().fileStream_.open(filePath, std::ios::app); // append mode
            if (!instance().fileStream_.is_open()) {
                std::cerr << "[Logger] Could not open log file: " << filePath << "\n";
                instance().logToFile_ = false;
            }
        }
    }

    static void debug  (const std::string& msg) { log(LogLevel::DEBUG,   msg); }
    static void info   (const std::string& msg) { log(LogLevel::INFO,    msg); }
    static void warning(const std::string& msg) { log(LogLevel::WARNING, msg); }
    static void error  (const std::string& msg) { log(LogLevel::ERROR,   msg); }

    // ── Special: log a price snapshot ────────────────────────────────────────
    static void logPrice(const std::string& symbol, double price, double changePercent) {
        std::ostringstream oss;
        oss << "PRICE | " << symbol << " | " << std::fixed << std::setprecision(2) << price << " | " << (changePercent >= 0 ? "+" : "") << changePercent << "%";
        log(LogLevel::INFO, oss.str());
    }

    // ── Cleanup ──────────────────────────────────────────────────────────────
    static void shutdown() {
        if (instance().fileStream_.is_open()){
            instance().fileStream_.close();}
    }

private:

    // ── Singleton (one logger for whole app) ─────────────────────────────────
    static Logger& instance() {
        static Logger logger;   // created once, lives for app lifetime
        return logger;
    }

    Logger()  = default;
    ~Logger() = default;
    Logger(const Logger&) = delete;             // prevent copying
    Logger& operator=(const Logger&) = delete;  // prevent copying

    // ── Core log function ─────────────────────────────────────────────────────
    static void log(LogLevel level, const std::string& msg) {
        if (level < instance().minLevel_) return;  // filter by level

        std::lock_guard<std::mutex> lock(instance().mutex_); // thread safe

        std::string entry = buildEntry(level, msg);

        // Always print to console
        auto& out = (level == LogLevel::ERROR) ? std::cerr : std::cout;
        out << colorize(level, entry) << "\n";

        // Optionally write to file (no color codes in file)
        if (instance().logToFile_ && instance().fileStream_.is_open()){
            instance().fileStream_ << entry << "\n";}
    }

    // ── Build the log line ────────────────────────────────────────────────────
    static std::string buildEntry(LogLevel level, const std::string& msg) {
        std::ostringstream oss;
        oss << "[" << timestamp() << "] "
            << "[" << levelStr(level) << "] "
            << msg;
        return oss.str();
    }

    // ── Helpers ───────────────────────────────────────────────────────────────
    static std::string timestamp() {
        auto now  = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::ostringstream oss;
        oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    static std::string levelStr(LogLevel level) {
        switch (level) {
            case LogLevel::DEBUG:   return "DEBUG";
            case LogLevel::INFO:    return "INFO ";
            case LogLevel::WARNING: return "WARN ";
            case LogLevel::ERROR:   return "ERROR";
        }
        return "?????";
    }

    static std::string colorize(LogLevel level, const std::string& entry) {
        switch (level) {
            case LogLevel::DEBUG:   return "\033[90m" + entry + "\033[0m"; // grey
            case LogLevel::INFO:    return "\033[37m" + entry + "\033[0m"; // white
            case LogLevel::WARNING: return "\033[33m" + entry + "\033[0m"; // yellow
            case LogLevel::ERROR:   return "\033[31m" + entry + "\033[0m"; // red
        }
        return entry;
    }

    // ── State ─────────────────────────────────────────────────────────────────
    bool logToFile_  = false;
    LogLevel minLevel_   = LogLevel::INFO;
    std::ofstream fileStream_;
    std::mutex mutex_;        // makes logging thread-safe
};

} // namespace StockTracker