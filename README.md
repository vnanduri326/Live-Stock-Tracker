Built a real-time stock tracker in C++ that pulls live stock information from the Finnhub API and returns it in a color-coded dashboard. Implemented a thread-safe polling loop using std::atomic and std::mutex to refresh and return live stock data every ten seconds. Integrated libcurl for HTTP requests and nlohmann/json for API response parsing, with robust error handling for network and API failures.
To set it up:
1. Download all files
2. Go to finnhub and get an API key
3. Put the key into the .env file
4. Enter desired companies by stock symbol into watchlist.txt
5. Open project root, make a build directory, then run make, then ./stock_tracker# Live-Stock-Tracker
