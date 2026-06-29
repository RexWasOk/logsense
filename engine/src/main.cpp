#include <iostream>
#include "../include/parser.h"
#include "../include/indexer.h"

int main() {
    std::cout << "=== Logsense — Day 2 Test ===\n\n";

    // generate and parse logs
    Parser::generate_sample_logs("../logs/sample.log", 10000);
    std::vector<LogEntry> entries =
        Parser::parse_file("../logs/sample.log");

    // build index
    Indexer indexer;
    indexer.build(entries);

    // print index stats
    IndexStats stats = indexer.get_stats();
    std::cout << "\nIndex stats:\n";
    std::cout << "Total entries : " << stats.total_entries  << "\n";
    std::cout << "Unique tokens : " << stats.unique_tokens  << "\n";
    std::cout << "Index size    : " << stats.index_size_bytes/1024
              << " KB\n";

    // test keyword search
    std::cout << "\n--- Search: '500' ---\n";
    auto results = indexer.search("500");
    std::cout << "Found " << results.size() << " entries\n";
    for (int i = 0; i < 3 && i < (int)results.size(); i++) {
        const LogEntry& e = indexer.get_entry(results[i]);
        std::cout << e.ip << " " << e.method << " "
                  << e.endpoint << " " << e.status << "\n";
    }

    // test multi-token AND search
    std::cout << "\n--- Search: '500 api' ---\n";
    auto results2 = indexer.search("500 api");
    std::cout << "Found " << results2.size() << " entries\n";
    for (int i = 0; i < 3 && i < (int)results2.size(); i++) {
        const LogEntry& e = indexer.get_entry(results2[i]);
        std::cout << e.ip << " " << e.method << " "
                  << e.endpoint << " " << e.status << "\n";
    }

    // test filter by status
    std::cout << "\n--- Filter: status 404 ---\n";
    auto results3 = indexer.filter_by_status(404);
    std::cout << "Found " << results3.size() << " entries\n";

    // test filter by IP
    std::cout << "\n--- Filter: IP 192.168.1.1 ---\n";
    auto results4 = indexer.filter_by_ip("192.168.1.1");
    std::cout << "Found " << results4.size() << " entries\n";

    return 0;
}