#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <chrono>
#include "parser.h"

// stats about the index
struct IndexStats {
    size_t total_entries;
    size_t unique_tokens;
    size_t index_size_bytes;
    double build_time_ms;
};

class Indexer {
public:
    // build index from parsed log entries
    void build(const std::vector<LogEntry>& entries);

    // search — returns matching entry indices
    std::vector<int> search(const std::string& query) const;

    // filter by status code
    std::vector<int> filter_by_status(int status) const;

    // filter by IP address
    std::vector<int> filter_by_ip(const std::string& ip) const;

    // filter by endpoint
    std::vector<int> filter_by_endpoint(const std::string& endpoint) const;

    // get stats about the index
    IndexStats get_stats() const;

    // get entry by index
    const LogEntry& get_entry(int idx) const;

    // total entries in index
    size_t size() const;

private:
    // the inverted index: token → set of entry indices
    std::unordered_map<std::string,
                       std::vector<int>> index_;

    // all log entries stored in order
    std::vector<LogEntry> entries_;

    // specialized indexes for fast filtering
    std::unordered_map<int, std::vector<int>>         status_index_;
    std::unordered_map<std::string, std::vector<int>> ip_index_;
    std::unordered_map<std::string, std::vector<int>> endpoint_index_;

    // helpers
    std::vector<std::string> tokenize(const LogEntry& entry) const;
    std::string              lowercase(const std::string& s) const;
};