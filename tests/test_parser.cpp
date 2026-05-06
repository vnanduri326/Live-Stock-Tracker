#include <cassert>
#include <iostream>
#include "../include/parser/json_parser.h"
#include "../include/utils/logger.h"

using namespace StockTracker;

void test_valid_quote() {
    JsonParser parser;
    std::string json = R"({
        "c": 189.50,
        "o": 187.20,
        "h": 190.10,
        "l": 186.80,
        "pc": 187.20,
        "d": 2.30,
        "dp": 1.23,
        "v": 54200000
    })";

    StockData data = parser.parseQuote(json, "AAPL");

    assert(data.symbol == "AAPL");
    assert(data.price == 189.50);
    assert(data.change == 2.30);
    assert(data.changePercent == 1.23);
    assert(data.volume == 54200000);

    std::cout << "✅ test_valid_quote passed\n";
}

void test_missing_field() {
    JsonParser parser;
    // volume field missing
    std::string json = R"({"c":189.50,"d":2.30,"dp":1.23})";

    StockData data = parser.parseQuote(json, "AAPL");

    assert(data.price  == 189.50);
    assert(data.volume == 0);    // fallback value

    std::cout << "✅ test_missing_field passed\n";
}

void test_empty_json() {
    JsonParser parser;
    bool threw = false;
    try {
        parser.parseQuote("", "AAPL");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);
    std::cout << "✅ test_empty_json passed\n";
}

void test_bad_json() {
    JsonParser parser;
    bool threw = false;
    try {
        parser.parseQuote("<html>error</html>", "AAPL");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);
    std::cout << "✅ test_bad_json passed\n";
}

int main() {
    Logger::init(false, "", LogLevel::ERROR); // suppress logs during tests

    test_valid_quote();
    test_missing_field();
    test_empty_json();
    test_bad_json();

    std::cout << "\n✅ All parser tests passed\n";
    return 0;
}