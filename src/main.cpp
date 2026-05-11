#include "FileTape.h"
#include "TapeConfig.h"
#include "TapeSorter.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void printUsage(const char* argv0) {
    std::cerr << "Usage: " << argv0
              << " <input_tape> <output_tape> [config_file]\n"
              << "\n"
              << "  input_tape   - binary file with int32_t elements\n"
              << "  output_tape  - destination binary file (created/overwritten)\n"
              << "  config_file  - optional path to config (default: config.cfg)\n";
}

}

int main(int argc, char* argv[]) {
    namespace fs = std::filesystem;
    using namespace tape_sort;

    if (argc < 3) {
        printUsage(argv[0]);
        return 1;
    }

    const std::string input_path  = argv[1];
    const std::string output_path = argv[2];
    const std::string config_path = (argc >= 4) ? argv[3] : "config.cfg";

    TapeConfig config = TapeConfig::fromFile(config_path);
    std::cout << "[main] Config loaded from " << config_path << "\n"
              << "  read_delay_ms   = " << config.read_delay_ms   << "\n"
              << "  write_delay_ms  = " << config.write_delay_ms  << "\n"
              << "  rewind_delay_ms = " << config.rewind_delay_ms << "\n"
              << "  shift_delay_ms  = " << config.shift_delay_ms  << "\n"
              << "  memory_limit    = " << config.memory_limit_bytes << " bytes\n";

    if (!fs::exists(input_path)) {
        std::cerr << "[main] Input file not found: " << input_path << "\n";
        return 1;
    }

    try {
        FileTape input_tape(input_path, config);

        size_t n = input_tape.size();
        std::cout << "[main] Input tape: " << n << " elements\n";

        {
            std::ofstream ofs(output_path, std::ios::binary | std::ios::trunc);
            if (!ofs) {
                std::cerr << "[main] Cannot create output file: " << output_path << "\n";
                return 1;
            }
            if (n > 0) {
                std::vector<int32_t> zeros(n, 0);
                ofs.write(reinterpret_cast<const char*>(zeros.data()),
                          static_cast<std::streamsize>(n * sizeof(int32_t)));
            }
        }

        FileTape output_tape(output_path, config);

        TapeSorter sorter(config, "tmp");
        sorter.sort(input_tape, output_tape);

        std::cout << "[main] Sorting complete -> " << output_path << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[main] Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
