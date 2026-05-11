#pragma once

#include <cstddef>
#include <string>

namespace tape_sort {

struct TapeConfig final {
    int    read_delay_ms      = 0;
    int    write_delay_ms     = 0;
    int    rewind_delay_ms    = 0;
    int    shift_delay_ms     = 0;
    size_t memory_limit_bytes = 4096;

    static TapeConfig fromFile(const std::string& path);
};

}
