#include <iostream>
#include "../include/parser.h"

int main() {
    // step 1: generate 1000 sample logs
    std::cout << "=== Logsense — Day 1 Test ===\n\n";

    Parser::generate_sample_logs("../logs/sample.log", 1000);

    // step 2: parse them back
    std::vector<LogEntry> entries =
        Parser::parse_file("../logs/sample.log");

    // step 3: print first 5 entries
    std::cout << "\nFirst 5 parsed entries:\n";
    std::cout << std::string(60, '-') << "\n";

    for (int i = 0; i < 5 && i < (int)entries.size(); i++) {
        std::cout << "IP:       " << entries[i].ip       << "\n";
        std::cout << "Time:     " << entries[i].timestamp << "\n";
        std::cout << "Method:   " << entries[i].method   << "\n";
        std::cout << "Endpoint: " << entries[i].endpoint << "\n";
        std::cout << "Status:   " << entries[i].status   << "\n";
        std::cout << "Size:     " << entries[i].size     << "\n";
        std::cout << std::string(60, '-') << "\n";
    }

    // step 4: count status codes
    int s200=0, s404=0, s500=0, other=0;
    for (const auto& e : entries) {
        if      (e.status == 200) s200++;
        else if (e.status == 404) s404++;
        else if (e.status == 500) s500++;
        else other++;
    }

    std::cout << "\nStatus code breakdown:\n";
    std::cout << "200 OK:        " << s200  << "\n";
    std::cout << "404 Not Found: " << s404  << "\n";
    std::cout << "500 Error:     " << s500  << "\n";
    std::cout << "Other:         " << other << "\n";

    return 0;
}