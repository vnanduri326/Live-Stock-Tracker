#pragma once
#include <string>
#include <chrono>
#include <vector>

struct StockData{
    std::string symbol;
    double price;
    double open;
    double high;
    double low;
    double prevClose;
    double change; //price - prevClose
    double changePercent;
    long volume;

    std::chrono::system_clock::time_point lastUpdated;
};
struct WatchlistEntry{
    std::string symbol;
    std::string displayName;
    double alertAbove;
    double alertBelow;
};
struct TrackerState {
    std::vector<StockData> quotes; 
    std::vector<WatchlistEntry> watchlist;  
    bool isMarketOpen;
}; 
