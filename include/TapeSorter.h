#pragma once

#include "ITape.h"
#include "TapeConfig.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace tape_sort {

class TapeSorter final {
public:
    explicit TapeSorter(const TapeConfig& config,
                        const std::string& tmp_dir = "tmp");

    ~TapeSorter() noexcept;

    void sort(ITape& input, ITape& output);

private:
    struct RunInfo {
        std::string path;
        int32_t     first_value = 0;
        int32_t     last_value  = 0;
    };

    struct SuperRun {
        std::vector<RunInfo> runs;
    };

    std::vector<RunInfo>  generateRuns(ITape& input);
    std::vector<SuperRun> buildSuperRuns(const std::vector<RunInfo>& run_infos);
    void                  kWayMerge(const std::vector<SuperRun>& super_runs, ITape& output);
    std::string           makeTempPath();
    void                  cleanupTempFiles() noexcept;

    TapeConfig               config_;
    std::string              tmp_dir_;
    std::vector<std::string> temp_files_;
    int                      temp_counter_ = 0;
    size_t                   K_;
    std::unique_ptr<int32_t[]> buffer_;
};

}
