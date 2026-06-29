#include <iostream>
#include <fstream>
#include <sstream>
#include <random>
#include <ctime>
#include "../include/parser.h"

/*
 * ═══════════════════════════════════════════════════════════
 *  Logsense — parser.cpp
 * ═══════════════════════════════════════════════════════════
 *
 *  DAY 1 — Log Parser
 *  -------------------
 *  Parses Apache/Nginx style Common Log Format (CLF) lines
 *  into structured LogEntry objects.
 *
 *  Log format:
 *  IP - - [timestamp] "METHOD endpoint protocol" status size
 *
 *  Example:
 *  192.168.1.1 - - [28/Jun/2025:14:23:01] "GET /api/users HTTP/1.1" 200 1234
 *
 *  Parsing strategy:
 *  - Use std::istringstream to tokenize by spaces
 *  - Extract timestamp between [ and ]
 *  - Extract request between " and "
 *  - Convert status and size to integers
 *  - Mark entries as invalid if format doesn't match
 *
 *  parse_file() reads the entire file line by line,
 *  skipping invalid entries and returning only valid ones.
 *
 *  generate_sample_logs() creates realistic synthetic logs
 *  for testing and benchmarking.
 * ═══════════════════════════════════════════════════════════
 */

LogEntry Parser::parse_line(const std::string& line) {
    LogEntry entry;
    entry.valid = false;

    // skip empty lines and comments
    if (line.empty() || line[0] == '#') return entry;

    std::istringstream ss(line);
    std::string token;

    // ── field 1: IP address ───────────────────────────────
    // first token before the first space is the IP
    if (!(ss >> entry.ip)) return entry;

    // ── field 2 & 3: skip the two dashes "- -" ────────────
    // these are ident and auth fields, always "-" in practice
    std::string dash1, dash2;
    if (!(ss >> dash1 >> dash2)) return entry;

    // ── field 4: timestamp ────────────────────────────────
    // format is [28/Jun/2025:14:23:01 +0000]
    // we read tokens until we find one ending with ]
    std::string ts_token;
    std::string full_timestamp;
    while (ss >> ts_token) {
        if (!full_timestamp.empty()) full_timestamp += " ";
        full_timestamp += ts_token;
        if (ts_token.back() == ']') break;
    }
    // strip the [ and ]
    if (full_timestamp.size() < 2) return entry;
    entry.timestamp = full_timestamp.substr(1, full_timestamp.size() - 2);

    // ── field 5: request line ─────────────────────────────
    // format is "GET /api/users HTTP/1.1"
    // read until we find the closing quote
    std::string request_token;
    std::string full_request;
    while (ss >> request_token) {
        if (!full_request.empty()) full_request += " ";
        full_request += request_token;
        if (request_token.back() == '"') break;
    }
    // strip the quotes
    if (full_request.size() < 2) return entry;
    std::string request = full_request.substr(1, full_request.size() - 2);

    // split request into method, endpoint, protocol
    std::istringstream req_ss(request);
    if (!(req_ss >> entry.method >> entry.endpoint >> entry.protocol))
        return entry;

    // ── field 6: status code ──────────────────────────────
    // HTTP status: 200, 301, 404, 500 etc.
    if (!(ss >> entry.status)) return entry;

    // ── field 7: response size ────────────────────────────
    // size in bytes, can be "-" if no body
    std::string size_str;
    if (!(ss >> size_str)) return entry;
    entry.size = (size_str == "-") ? 0 : std::stoi(size_str);

    entry.valid = true;
    return entry;
}

std::vector<LogEntry> Parser::parse_file(const std::string& filepath) {
    std::vector<LogEntry> entries;

    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Cannot open file: " << filepath << "\n";
        return entries;
    }

    std::string line;
    int line_num = 0;
    int valid_count = 0;

    while (std::getline(file, line)) {
        line_num++;
        LogEntry entry = parse_line(line);
        if (entry.valid) {
            entries.push_back(entry);
            valid_count++;
        }
    }

    std::cout << "[PARSER] Parsed " << valid_count
              << "/" << line_num << " lines successfully\n";

    return entries;
}

void Parser::generate_sample_logs(const std::string& filepath, int count) {
    // realistic sample data for generating fake logs
    std::vector<std::string> ips = {
        "192.168.1.1", "192.168.1.2", "10.0.0.1",
        "172.16.0.5", "192.168.2.10", "10.0.0.42"
    };
    std::vector<std::string> methods = {
        "GET", "GET", "GET", "POST", "PUT", "DELETE"
    };
    std::vector<std::string> endpoints = {
        "/api/users", "/api/login", "/api/data",
        "/api/products", "/api/orders", "/health",
        "/api/search", "/api/profile", "/static/main.js"
    };
    std::vector<int> statuses = {
        200, 200, 200, 200, 201, 301,
        400, 401, 403, 404, 500, 503
    };
    // weights — most requests should be 200
    // 500s should be rare (for anomaly detection to find)
    std::vector<int> status_weights = {
        40, 20, 10, 5, 5, 3,
        3, 3, 2, 5, 2, 2
    };

    std::mt19937 rng(42);  // fixed seed for reproducibility

    // build weighted status distribution
    std::vector<int> weighted_statuses;
    for (int i = 0; i < (int)statuses.size(); i++)
        for (int j = 0; j < status_weights[i]; j++)
            weighted_statuses.push_back(statuses[i]);

    std::uniform_int_distribution<> ip_dist(0, ips.size()-1);
    std::uniform_int_distribution<> method_dist(0, methods.size()-1);
    std::uniform_int_distribution<> endpoint_dist(0, endpoints.size()-1);
    std::uniform_int_distribution<> status_dist(0, weighted_statuses.size()-1);
    std::uniform_int_distribution<> size_dist(100, 50000);

    std::ofstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Cannot create file: " << filepath << "\n";
        return;
    }

    // generate logs with timestamps starting from now
    time_t base_time = time(nullptr) - count; // start count seconds ago

    for (int i = 0; i < count; i++) {
        time_t t = base_time + i;
        struct tm* tm_info = localtime(&t);
        char time_buf[64];
        strftime(time_buf, sizeof(time_buf),
                 "%d/%b/%Y:%H:%M:%S +0000", tm_info);

        std::string ip       = ips[ip_dist(rng)];
        std::string method   = methods[method_dist(rng)];
        std::string endpoint = endpoints[endpoint_dist(rng)];
        int status           = weighted_statuses[status_dist(rng)];
        int size             = size_dist(rng);

        // inject anomaly bursts every 200 entries
        // this gives the ML something real to detect
        if (i % 200 < 10) status = 500;

        file << ip << " - - [" << time_buf << "] \""
             << method << " " << endpoint << " HTTP/1.1\" "
             << status << " " << size << "\n";
    }

    std::cout << "[GENERATOR] Generated " << count
              << " log entries -> " << filepath << "\n";
}