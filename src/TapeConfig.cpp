#include "TapeConfig.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace tape_sort {

TapeConfig TapeConfig::fromFile(const std::string& path) {
    TapeConfig cfg;

    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[TapeConfig] Cannot open config file: " << path
                  << " — using defaults.\n";
        return cfg;
    }

    std::string line;
    while (std::getline(file, line)) {
        auto comment_pos = line.find('#');
        if (comment_pos != std::string::npos)
            line = line.substr(0, comment_pos);

        auto eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key   = line.substr(0, eq);
        std::string value = line.substr(eq + 1);

        auto trim = [](std::string& s) {
            const auto start = s.find_first_not_of(" \t\r");
            if (start == std::string::npos) { s.clear(); return; }
            const auto end = s.find_last_not_of(" \t\r");
            s.erase(end + 1);
            s.erase(0, start);
        };
        trim(key);
        trim(value);

        if (value.empty()) continue;

        try {
            if (key == "read_delay_ms")
                cfg.read_delay_ms = std::stoi(value);
            else if (key == "write_delay_ms")
                cfg.write_delay_ms = std::stoi(value);
            else if (key == "rewind_delay_ms")
                cfg.rewind_delay_ms = std::stoi(value);
            else if (key == "shift_delay_ms")
                cfg.shift_delay_ms = std::stoi(value);
            else if (key == "memory_limit_bytes")
                cfg.memory_limit_bytes = static_cast<size_t>(std::stoull(value));
            else
                std::cerr << "[TapeConfig] Unknown key: " << key << "\n";
        } catch (const std::exception& e) {
            std::cerr << "[TapeConfig] Parse error for key=" << key
                      << " value=" << value << ": " << e.what() << "\n";
        }
    }

    return cfg;
}

}
