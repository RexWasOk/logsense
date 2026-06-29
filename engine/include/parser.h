#pragma once
#include <string>
#include <vector>
#include <cstdint>

// one parsed log line
struct LogEntry {
    std::string ip;
    std::string timestamp;
    std::string method;       // GET, POST, PUT, DELETE
    std::string endpoint;     // /api/users
    std::string protocol;     // HTTP/1.1
    int         status;       // 200, 404, 500
    int         size;         // response size in bytes
    bool        valid;        // false if line couldn't be parsed
};

class Parser {
public:
    // parse a single log line into a LogEntry
    static LogEntry parse_line(const std::string& line);

    // parse an entire log file, returns all valid entries
    static std::vector<LogEntry> parse_file(const std::string& filepath);

    // generate synthetic logs for testing
    static void generate_sample_logs(const std::string& filepath, int count);
};