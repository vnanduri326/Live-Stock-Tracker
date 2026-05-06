#pragma once

#include <string>
#include <curl/curl.h>
#include <sstream>
#include <stdexcept>
#include "../utils/logger.h"

namespace StockTracker {

// ─── Response Structure ───────────────────────────────────────────────────────

struct HttpResponse {
    int         statusCode;   // 200, 404, 429, 500 etc.
    std::string body;         // raw response text (usually JSON)
    bool        success;      // true if statusCode == 200
};

// ─── HTTP Client ──────────────────────────────────────────────────────────────

class HttpClient {
public:

    // ── Constructor / Destructor ─────────────────────────────────────────────
    HttpClient(const std::string& apiKey, const std::string& baseUrl) : apiKey_(apiKey), baseUrl_(baseUrl) {
        curl_global_init(CURL_GLOBAL_DEFAULT);  // init once for whole app
        Logger::info("HttpClient initialized — base: " + baseUrl);
    }

    ~HttpClient() {
        curl_global_cleanup();  // clean up when app exits
    }

    // ── Main fetch method ────────────────────────────────────────────────────
    HttpResponse get(const std::string& endpoint) {
        std::string url = buildUrl(endpoint);
        Logger::debug("GET " + url);

        CURL* curl = curl_easy_init();
        if (!curl) {
            Logger::error("curl_easy_init() failed");
            return { 0, "", false };
        }

        HttpResponse response;
        std::string  rawBody;

        // Configure curl options
        curl_easy_setopt(curl, CURLOPT_URL,           url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA,     &rawBody);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT,       10L);      // 10s timeout
        curl_easy_setopt(curl, CURLOPT_USERAGENT,     "StockTracker/1.0");

        // Perform the request
        CURLcode result = curl_easy_perform(curl);

        if (result != CURLE_OK) {
            // Network level failure (no internet, DNS fail etc.)
            std::string err = curl_easy_strerror(result);
            Logger::error("curl failed: " + err);
            curl_easy_cleanup(curl);
            return { 0, "", false };
        }

        // Get HTTP status code
        long httpCode = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);
        curl_easy_cleanup(curl);

        response.statusCode = static_cast<int>(httpCode);
        response.body       = rawBody;
        response.success    = (httpCode == 200);

        logResponse(response, endpoint);
        return response;
    }

    // ── Convenience: fetch a specific stock quote ─────────────────────────────
    HttpResponse fetchQuote(const std::string& symbol) {
        return get("/quote?symbol=" + symbol + "&token=" + apiKey_);
    }

private:

    std::string apiKey_;
    std::string baseUrl_;

    // ── Build full URL from endpoint ─────────────────────────────────────────
    std::string buildUrl(const std::string& endpoint) const {
        // If endpoint already has token, don't add baseUrl
        if (endpoint.find("http") == 0) return endpoint;
        return baseUrl_ + endpoint;
    }

    // ── Log the result of a request ──────────────────────────────────────────
    void logResponse(const HttpResponse& res, const std::string& endpoint) const {
        std::string msg = "HTTP " + std::to_string(res.statusCode)
                        + " ← " + endpoint;
        if (res.success) {
            Logger::debug(msg);
        } else {
            Logger::warning(msg + handleStatusCode(res.statusCode));
        }
    }

    // ── Human readable status code meanings ──────────────────────────────────
    std::string handleStatusCode(int code) const {
        switch (code) {
            case 401: return " — invalid API key";
            case 403: return " — access forbidden";
            case 404: return " — symbol not found";
            case 429: return " — rate limit hit, slow down";
            case 500: return " — API server error";
            default:  return " — unexpected error";
        }
    }

    // ── curl write callback — collects response body ─────────────────────────
    static size_t writeCallback(void* contents, size_t size, size_t nmemb, std::string* output) {
        size_t totalSize = size * nmemb;
        output->append(static_cast<char*>(contents), totalSize);
        return totalSize;  // must return bytes written or curl aborts
    }
};

} // namespace StockTracker