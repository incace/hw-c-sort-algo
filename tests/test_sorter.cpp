#include "FileTape.h"
#include "TapeConfig.h"
#include "TapeSorter.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <vector>

using namespace tape_sort;

namespace fs = std::filesystem;

namespace {

TapeConfig zeroCfg(size_t mem_bytes = 64) {
    TapeConfig c;
    c.memory_limit_bytes = mem_bytes;
    return c;
}

void writeBinaryFile(const std::string& path, const std::vector<int32_t>& data) {
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    ofs.write(reinterpret_cast<const char*>(data.data()),
              static_cast<std::streamsize>(data.size() * sizeof(int32_t)));
}

std::vector<int32_t> readBinaryFile(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    std::vector<int32_t> result;
    int32_t v;
    while (ifs.read(reinterpret_cast<char*>(&v), sizeof(int32_t)))
        result.push_back(v);
    return result;
}

}

class TapeSorterTest : public ::testing::Test {
protected:
    static constexpr const char* kInput  = "tmp/sort_input.bin";
    static constexpr const char* kOutput = "tmp/sort_output.bin";
    static constexpr const char* kTmpDir = "tmp/sort_runs";

    void SetUp() override {
        fs::create_directories("tmp");
        fs::create_directories(kTmpDir);
    }

    void TearDown() override {
        std::error_code ec;
        fs::remove(kInput,  ec);
        fs::remove(kOutput, ec);
        fs::remove_all(kTmpDir, ec);
    }

    std::vector<int32_t> sortData(const std::vector<int32_t>& data, size_t mem_bytes = 64) {
        writeBinaryFile(kInput, data);

        TapeConfig cfg = zeroCfg(mem_bytes);
        FileTape input_tape(kInput, cfg);

        writeBinaryFile(kOutput, std::vector<int32_t>(data.size(), 0));
        FileTape output_tape(kOutput, cfg);

        TapeSorter sorter(cfg, kTmpDir);
        sorter.sort(input_tape, output_tape);

        return readBinaryFile(kOutput);
    }
};

TEST_F(TapeSorterTest, EmptyInput) {
    auto result = sortData({});
    EXPECT_TRUE(result.empty());
}

TEST_F(TapeSorterTest, SingleElement) {
    auto result = sortData({42});
    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0], 42);
}

TEST_F(TapeSorterTest, AlreadySorted) {
    std::vector<int32_t> data = {1, 2, 3, 4, 5, 6, 7, 8};
    auto result = sortData(data, 32);
    EXPECT_EQ(result, data);
}

TEST_F(TapeSorterTest, ReverseSorted) {
    std::vector<int32_t> data = {8, 7, 6, 5, 4, 3, 2, 1};
    auto result = sortData(data, 16);
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, RandomSmall) {
    std::vector<int32_t> data = {5, 3, 8, 1, 9, 2, 7, 4, 6, 0};
    auto result = sortData(data, 16);
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, TinyMemory_OneElementHeap) {
    std::vector<int32_t> data = {9, 1, 5, 3, 7, 2, 6, 4, 8, 0};
    auto result = sortData(data, 4);
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, LargeHeapFitsAll_SingleRun) {
    std::vector<int32_t> data = {50, 10, 30, 40, 20, 60, 70};
    auto result = sortData(data, 1024);
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, DuplicateValues) {
    std::vector<int32_t> data = {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5};
    auto result = sortData(data, 16);
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, NegativeValues) {
    std::vector<int32_t> data = {-5, 3, -1, 0, -3, 2, -2, 1};
    auto result = sortData(data, 16);
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, AllSameValues) {
    std::vector<int32_t> data(20, 7);
    auto result = sortData(data, 16);
    EXPECT_EQ(result, data);
}

TEST_F(TapeSorterTest, LargerRandom) {
    const int N = 500;
    std::mt19937 rng(12345);
    std::uniform_int_distribution<int32_t> dist(-10000, 10000);
    std::vector<int32_t> data(N);
    for (auto& v : data) v = dist(rng);

    auto result = sortData(data, 64);
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, NaturalMergeOptimisation_PartiallyOrdered) {
    std::vector<int32_t> data;
    for (int i = 0; i < 100; ++i) data.push_back(i);
    std::swap(data[10], data[11]);
    std::swap(data[50], data[51]);

    auto result = sortData(data, 32);
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, IntMinMax) {
    std::vector<int32_t> data = {INT32_MAX, 0, INT32_MIN, -1, 1};
    auto result = sortData(data, 16);
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(result, expected);
}
