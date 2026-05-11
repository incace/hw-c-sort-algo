#include "FileTape.h"
#include "TapeConfig.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

using namespace tape_sort;

namespace fs = std::filesystem;

class FileTapeTest : public ::testing::Test {
protected:
    static constexpr const char* kPath = "tmp/test_tape.bin";

    void SetUp() override {
        fs::create_directories("tmp");
    }

    void TearDown() override {
        std::error_code ec;
        fs::remove(kPath, ec);
    }

    TapeConfig zeroCfg() const { return TapeConfig{}; }

    void writeBinary(const std::string& path, const std::vector<int32_t>& data) {
        std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
        ofs.write(reinterpret_cast<const char*>(data.data()),
                  static_cast<std::streamsize>(data.size() * sizeof(int32_t)));
    }
};

TEST_F(FileTapeTest, CreateEmptyTape) {
    auto tape = FileTape::create(kPath, zeroCfg());
    EXPECT_EQ(tape.size(), 0u);
    EXPECT_TRUE(tape.isEnd());
    EXPECT_EQ(tape.position(), 0u);
}

TEST_F(FileTapeTest, WriteAndReadSingleElement) {
    auto tape = FileTape::create(kPath, zeroCfg());
    tape.write(42);
    EXPECT_EQ(tape.size(), 1u);

    tape.rewind();
    EXPECT_EQ(tape.read(), 42);
}

TEST_F(FileTapeTest, WriteMultipleElements) {
    auto tape = FileTape::create(kPath, zeroCfg());
    std::vector<int32_t> data = {10, 20, 30, 40, 50};
    for (auto v : data) {
        tape.write(v);
        tape.moveForward();
    }
    EXPECT_EQ(tape.size(), data.size());

    tape.rewind();
    for (auto expected : data) {
        EXPECT_EQ(tape.read(), expected);
        tape.moveForward();
    }
}

TEST_F(FileTapeTest, MoveBackwardWorks) {
    auto tape = FileTape::create(kPath, zeroCfg());
    for (int32_t v : {1, 2, 3}) { tape.write(v); tape.moveForward(); }

    tape.rewind();
    tape.moveForward();
    tape.moveForward();
    EXPECT_EQ(tape.position(), 2u);

    tape.moveBackward();
    EXPECT_EQ(tape.position(), 1u);
    EXPECT_EQ(tape.read(), 2);
}

TEST_F(FileTapeTest, MoveBackwardAtBeginningReturnsFalse) {
    auto tape = FileTape::create(kPath, zeroCfg());
    tape.write(5);
    tape.rewind();
    EXPECT_FALSE(tape.moveBackward());
    EXPECT_EQ(tape.position(), 0u);
}

TEST_F(FileTapeTest, IsEndAfterLastElement) {
    auto tape = FileTape::create(kPath, zeroCfg());
    tape.write(99);
    tape.rewind();
    EXPECT_FALSE(tape.isEnd());
    tape.moveForward();
    EXPECT_TRUE(tape.isEnd());
}

TEST_F(FileTapeTest, RewindResetsPosition) {
    auto tape = FileTape::create(kPath, zeroCfg());
    for (int32_t v : {1, 2, 3}) { tape.write(v); tape.moveForward(); }
    tape.rewind();
    EXPECT_EQ(tape.position(), 0u);
    EXPECT_EQ(tape.read(), 1);
}

TEST_F(FileTapeTest, OpenExistingFile) {
    std::vector<int32_t> data = {7, 14, 21};
    writeBinary(kPath, data);

    FileTape tape(kPath, zeroCfg());
    EXPECT_EQ(tape.size(), 3u);

    for (auto expected : data) {
        EXPECT_EQ(tape.read(), expected);
        tape.moveForward();
    }
}

TEST_F(FileTapeTest, OverwriteElementInPlace) {
    writeBinary(kPath, {1, 2, 3});
    FileTape tape(kPath, zeroCfg());

    tape.moveForward();
    tape.write(99);
    tape.rewind();

    EXPECT_EQ(tape.read(), 1);  tape.moveForward();
    EXPECT_EQ(tape.read(), 99); tape.moveForward();
    EXPECT_EQ(tape.read(), 3);
}

TEST_F(FileTapeTest, NegativeValues) {
    auto tape = FileTape::create(kPath, zeroCfg());
    std::vector<int32_t> data = {-100, 0, INT32_MIN, INT32_MAX, -1};
    for (auto v : data) { tape.write(v); tape.moveForward(); }

    tape.rewind();
    for (auto expected : data) {
        EXPECT_EQ(tape.read(), expected);
        tape.moveForward();
    }
}
