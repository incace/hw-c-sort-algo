#include "TapeSorter.h"
#include "FileTape.h"

#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <memory>
#include <queue>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;

namespace tape_sort {

TapeSorter::TapeSorter(const TapeConfig& config, const std::string& tmp_dir)
    : config_(config)
    , tmp_dir_(tmp_dir)
    , K_(std::max<size_t>(1, config.memory_limit_bytes / sizeof(int32_t)))
    , buffer_(std::make_unique<int32_t[]>(K_ + 1))
{
    fs::create_directories(tmp_dir_);
}

TapeSorter::~TapeSorter() noexcept {
    cleanupTempFiles();
}

void TapeSorter::sort(ITape& input, ITape& output) {
    input.rewind();

    std::vector<RunInfo> run_infos = generateRuns(input);

    if (run_infos.empty()) return;

    std::vector<SuperRun> super_runs = buildSuperRuns(run_infos);

    output.rewind();
    kWayMerge(super_runs, output);
}

std::vector<TapeSorter::RunInfo> TapeSorter::generateRuns(ITape& input) {
    const auto     cmp = std::greater<int32_t>{};
    int32_t* const buf = buffer_.get();
    size_t heap_size   = 0;
    size_t frozen_size = 0;

    auto heap_push = [&](int32_t v) {
        buf[heap_size++] = v;
        std::push_heap(buf, buf + heap_size, cmp);
    };
    auto heap_pop = [&]() -> int32_t {
        std::pop_heap(buf, buf + heap_size, cmp);
        return buf[--heap_size];
    };
    auto frozen_push = [&](int32_t v) {
        buf[K_ - frozen_size] = v;
        ++frozen_size;
    };

    while (heap_size < K_ && !input.isEnd()) {
        buf[heap_size++] = input.read();
        input.moveForward();
    }
    std::make_heap(buf, buf + heap_size, cmp);

    if (heap_size == 0) return {};

    std::vector<RunInfo> run_infos;
    std::string cur_path     = makeTempPath();
    FileTape    cur_tape     = FileTape::create(cur_path, config_);
    int32_t     last_written  = INT32_MIN;
    int32_t     first_written = INT32_MIN;
    bool        wrote_any     = false;

    auto emit = [&](int32_t val) {
        if (!wrote_any) first_written = val;
        cur_tape.write(val);
        cur_tape.moveForward();
        last_written = val;
        wrote_any    = true;
    };

    while (heap_size > 0) {
        bool    input_available = !input.isEnd();
        int32_t X               = 0;
        if (input_available) {
            X = input.read();
            input.moveForward();
        }

        if (!input_available) {
            emit(heap_pop());
        } else if (X < last_written) {
            frozen_push(X);
            emit(heap_pop());
        } else {
            if (X <= buf[0]) {
                emit(X);
            } else {
                heap_push(X);
                emit(heap_pop());
            }
        }

        if (heap_size == 0) {
            if (wrote_any)
                run_infos.push_back({cur_path, first_written, last_written});

            if (frozen_size > 0) {
                cur_path = makeTempPath();
                cur_tape = FileTape::create(cur_path, config_);

                int32_t* frozen_start = buf + K_ - frozen_size + 1;
                std::move(frozen_start, frozen_start + frozen_size, buf);
                std::make_heap(buf, buf + frozen_size, cmp);
                heap_size   = frozen_size;
                frozen_size = 0;

                last_written  = INT32_MIN;
                first_written = INT32_MIN;
                wrote_any     = false;
            }
        }
    }

    return run_infos;
}

std::vector<TapeSorter::SuperRun>
TapeSorter::buildSuperRuns(const std::vector<RunInfo>& run_infos) {
    std::vector<SuperRun> result;
    if (run_infos.empty()) return result;

    SuperRun current;
    current.runs.push_back(run_infos[0]);
    int32_t current_last = run_infos[0].last_value;

    size_t merged_count = 0;

    for (size_t i = 1, size = run_infos.size(); i < size; ++i) {
        const RunInfo& next = run_infos[i];

        if (current_last <= next.first_value) {
            current.runs.push_back(next);
            current_last = next.last_value;
            ++merged_count;
        } else {
            result.push_back(std::move(current));
            current.runs = {next};
            current_last = next.last_value;
        }
    }
    result.push_back(std::move(current));

    if (merged_count > 0) {
        std::cout << "[TapeSorter] Natural merge: " << run_infos.size()
                  << " runs -> " << result.size() << " super-runs ("
                  << merged_count << " free merges)\n";
    }

    return result;
}

namespace {

class MultiFileReader final {
public:
    MultiFileReader(const std::vector<std::string>& files,
                    const TapeConfig& config)
        : files_(files), config_(config) {
        openFile(0);
    }

    bool    exhausted() const noexcept { return exhausted_; }
    int32_t peek()      const noexcept { return current_value_; }

    void advance() {
        if (exhausted_) return;
        tape_->moveForward();
        if (!tape_->isEnd()) {
            current_value_ = tape_->read();
        } else {
            openFile(file_idx_ + 1);
        }
    }

private:
    void openFile(size_t idx) {
        while (idx < files_.size()) {
            tape_ = std::make_unique<FileTape>(files_[idx], config_);
            tape_->rewind();
            file_idx_ = idx;
            if (!tape_->isEnd()) {
                current_value_ = tape_->read();
                return;
            }
            ++idx;
        }
        exhausted_ = true;
    }

    std::vector<std::string>  files_;
    TapeConfig                config_;
    std::unique_ptr<FileTape> tape_;
    size_t                    file_idx_      = 0;
    int32_t                   current_value_ = 0;
    bool                      exhausted_     = false;
};

}

void TapeSorter::kWayMerge(const std::vector<SuperRun>& super_runs, ITape& output) {
    if (super_runs.empty()) return;

    auto filePaths = [](const SuperRun& sr) {
        std::vector<std::string> paths;
        paths.reserve(sr.runs.size());
        for (const auto& ri : sr.runs) paths.push_back(ri.path);
        return paths;
    };

    if (super_runs.size() == 1) {
        for (const auto& ri : super_runs[0].runs) {
            FileTape tape(ri.path, config_);
            tape.rewind();
            while (!tape.isEnd()) {
                output.write(tape.read());
                output.moveForward();
                tape.moveForward();
            }
        }
        return;
    }

    std::vector<MultiFileReader> readers;
    readers.reserve(super_runs.size());
    for (const auto& sr : super_runs)
        readers.emplace_back(filePaths(sr), config_);

    using Entry = std::pair<int32_t, size_t>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pq;

    for (size_t i = 0, size = readers.size(); i < size; ++i) {
        if (!readers[i].exhausted())
            pq.emplace(readers[i].peek(), i);
    }

    while (!pq.empty()) {
        auto [value, idx] = pq.top();
        pq.pop();

        output.write(value);
        output.moveForward();

        readers[idx].advance();
        if (!readers[idx].exhausted())
            pq.emplace(readers[idx].peek(), idx);
    }
}

std::string TapeSorter::makeTempPath() {
    std::string path = tmp_dir_ + "/run_" + std::to_string(temp_counter_++) + ".bin";
    temp_files_.push_back(path);
    return path;
}

void TapeSorter::cleanupTempFiles() noexcept {
    for (const auto& f : temp_files_) {
        std::error_code ec;
        fs::remove(f, ec);
    }
    temp_files_.clear();
}

}
