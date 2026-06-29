/*
 * ═══════════════════════════════════════════════════════════
 *  Logsense — indexer.cpp
 * ═══════════════════════════════════════════════════════════
 *
 *  DAY 2 — Inverted Index + Keyword Search
 *  ----------------------------------------
 *  Problem: with 100K+ log entries, scanning every entry
 *  for a keyword takes O(n) time — too slow for a live
 *  dashboard. We need sub-millisecond search.
 *
 *  Solution: an inverted index. Instead of storing
 *  document → words, we store word → documents.
 *  So searching "500" instantly returns every entry
 *  index containing "500" in O(1) time.
 *
 *  This is exactly how Google, Elasticsearch, and every
 *  search engine works under the hood.
 *
 *  ── Data structures ──────────────────────────────────────
 *  index_    : unordered_map<string, vector<int>>
 *              token → list of entry indices
 *              unordered_map gives O(1) average lookup
 *              via hashing (vs O(log n) for ordered map)
 *
 *  entries_  : vector<LogEntry>
 *              all log entries stored in insertion order
 *              indexed by integer position
 *
 *  status_index_   : unordered_map<int, vector<int>>
 *  ip_index_       : unordered_map<string, vector<int>>
 *  endpoint_index_ : unordered_map<string, vector<int>>
 *              specialized indexes for the most common
 *              filter operations — O(1) lookup by status,
 *              IP, or endpoint without touching main index
 *
 *  ── Tokenization ─────────────────────────────────────────
 *  Each LogEntry is broken into searchable tokens:
 *  - full IP + each octet ("192.168.1.1", "192", "168")
 *  - HTTP method lowercased ("get", "post")
 *  - full endpoint + each path part ("/api/users", "users")
 *  - status code as string ("500")
 *  - status category ("5xx", "4xx", "2xx")
 *  - response size as string
 *  - timestamp parts split by ":", "/", " "
 *  All tokens are lowercased for case-insensitive search.
 *
 *  ── Build process ────────────────────────────────────────
 *  Single pass through all entries:
 *  1. Tokenize each entry
 *  2. For each token, append entry index to index_[token]
 *  3. Simultaneously build status/ip/endpoint indexes
 *  Time complexity: O(n * t) where n = entries, t = tokens
 *  per entry (constant ~15 tokens, so effectively O(n))
 *
 *  ── Search: AND query ────────────────────────────────────
 *  Multi-token search uses set intersection:
 *  1. Get result set for first token
 *  2. For each subsequent token, intersect with its set
 *  3. Only entries matching ALL tokens are returned
 *  So "500 api login" returns entries that have ALL three.
 *  Uses unordered_set for O(1) intersection lookups.
 *
 *  ── Performance ──────────────────────────────────────────
 *  Build:  O(n) single pass
 *  Search: O(1) token lookup + O(k) intersection
 *          where k = result set size
 *  Filter: O(1) specialized index lookup
 *
 *  Tested with 10K entries — builds in <5ms,
 *  searches return in <1ms
 * ═══════════════════════════════════════════════════════════
 */


#include <iostream>
#include <algorithm>
#include <sstream>
#include "../include/indexer.h"


std::string Indexer::lowercase(const std::string& s) const {
    // converts string to lowercase for case-insensitive search
    std::string result = s;
    std::transform(result.begin(), result.end(),
                   result.begin(), ::tolower);
    return result;
}

std::vector<std::string> Indexer::tokenize(const LogEntry& entry) const {
    // breaks a log entry into searchable tokens
    std::vector<std::string> tokens;

    // add IP address as a whole and split by "."
    // so "192.168.1.1" adds tokens: "192.168.1.1", "192", "168"
    tokens.push_back(lowercase(entry.ip));
    std::istringstream ip_ss(entry.ip);
    std::string ip_part;
    while (std::getline(ip_ss, ip_part, '.'))
        if (!ip_part.empty()) tokens.push_back(ip_part);

    // add HTTP method lowercased
    tokens.push_back(lowercase(entry.method));

    // add endpoint as whole and split by "/"
    // so "/api/users" adds: "/api/users", "api", "users"
    tokens.push_back(lowercase(entry.endpoint));
    std::istringstream ep_ss(entry.endpoint);
    std::string ep_part;
    while (std::getline(ep_ss, ep_part, '/'))
        if (!ep_part.empty()) tokens.push_back(lowercase(ep_part));

    // add status code as string token
    tokens.push_back(std::to_string(entry.status));

    // add status category: "2xx", "4xx", "5xx"
    tokens.push_back(std::to_string(entry.status / 100) + "xx");

    // add size as string
    tokens.push_back(std::to_string(entry.size));

    // add protocol
    tokens.push_back(lowercase(entry.protocol));

    // add timestamp parts — split by ":", "/", " "
    std::string ts = entry.timestamp;
    for (char& c : ts)
        if (c == ':' || c == '/' || c == ' ') c = ' ';
    std::istringstream ts_ss(ts);
    std::string ts_part;
    while (ts_ss >> ts_part)
        tokens.push_back(lowercase(ts_part));

    return tokens;
}

void Indexer::build(const std::vector<LogEntry>& entries) {
    auto start = std::chrono::high_resolution_clock::now();

    // store all entries
    entries_ = entries;

    // clear existing indexes
    index_.clear();
    status_index_.clear();
    ip_index_.clear();
    endpoint_index_.clear();

    // build all indexes in one pass through entries
    for (int i = 0; i < (int)entries_.size(); i++) {
        const LogEntry& entry = entries_[i];

        // build inverted index from tokens
        std::vector<std::string> tokens = tokenize(entry);
        for (const auto& token : tokens)
            index_[token].push_back(i);

        // build specialized indexes for fast filtering
        status_index_[entry.status].push_back(i);
        ip_index_[entry.ip].push_back(i);
        endpoint_index_[entry.endpoint].push_back(i);
    }

    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end-start).count();

    std::cout << "[INDEXER] Built index for " << entries_.size()
              << " entries, " << index_.size()
              << " unique tokens in " << ms << "ms\n";
}

std::vector<int> Indexer::search(const std::string& query) const {
    // tokenize the query the same way we tokenized entries
    // split by spaces to get individual search terms
    std::vector<std::string> query_tokens;
    std::istringstream ss(query);
    std::string token;
    while (ss >> token)
        query_tokens.push_back(lowercase(token));

    if (query_tokens.empty()) return {};

    // start with results for first token
    // if token not in index, no results
    auto it = index_.find(query_tokens[0]);
    if (it == index_.end()) return {};

    // convert first token's results to a set for intersection
    std::unordered_set<int> result_set(
        it->second.begin(), it->second.end());

    // AND search: intersect with each subsequent token
    // only keep entries that match ALL query tokens
    for (int i = 1; i < (int)query_tokens.size(); i++) {
        auto it2 = index_.find(query_tokens[i]);
        if (it2 == index_.end()) return {};

        std::unordered_set<int> token_set(
            it2->second.begin(), it2->second.end());

        // keep only entries in both sets
        std::unordered_set<int> intersection;
        for (int idx : result_set)
            if (token_set.count(idx))
                intersection.insert(idx);

        result_set = intersection;
        if (result_set.empty()) return {};
    }

    // convert to sorted vector for consistent output
    std::vector<int> results(result_set.begin(), result_set.end());
    std::sort(results.begin(), results.end());
    return results;
}

std::vector<int> Indexer::filter_by_status(int status) const {
    auto it = status_index_.find(status);
    if (it == status_index_.end()) return {};
    return it->second;
}

std::vector<int> Indexer::filter_by_ip(const std::string& ip) const {
    auto it = ip_index_.find(ip);
    if (it == ip_index_.end()) return {};
    return it->second;
}

std::vector<int> Indexer::filter_by_endpoint(
        const std::string& endpoint) const {
    auto it = endpoint_index_.find(endpoint);
    if (it == endpoint_index_.end()) return {};
    return it->second;
}

const LogEntry& Indexer::get_entry(int idx) const {
    return entries_[idx];
}

size_t Indexer::size() const {
    return entries_.size();
}

IndexStats Indexer::get_stats() const {
    // calculate approximate memory usage of the index
    size_t bytes = 0;
    for (const auto& pair : index_)
        bytes += pair.first.size() +
                 pair.second.size() * sizeof(int);

    // rebuild time is stored during build — use 0 here
    // actual time is printed during build()
    return {
        entries_.size(),
        index_.size(),
        bytes,
        0.0
    };
}



