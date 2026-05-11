#include "FileTape.h"

#include <chrono>
#include <cstring>
#include <stdexcept>
#include <thread>

namespace tape_sort {

FileTape::FileTape(const std::string& path, const TapeConfig& config)
    : path_(path), config_(config) {
    file_.open(path, std::fstream::in | std::fstream::out | std::fstream::binary);
    if (!file_.is_open())
        throw std::runtime_error("FileTape: cannot open file: " + path);

    file_.seekg(0, std::fstream::end);
    auto bytes = static_cast<std::size_t>(file_.tellg());
    size_ = bytes / sizeof(int32_t);
    file_.seekg(0);
}

FileTape FileTape::create(const std::string& path, const TapeConfig& config) {
    {
        std::ofstream tmp(path, std::ios::binary | std::ios::trunc);
        if (!tmp.is_open())
            throw std::runtime_error("FileTape::create: cannot create file: " + path);
    }

    std::fstream file(path, std::fstream::in | std::fstream::out | std::fstream::binary);
    if (!file.is_open())
        throw std::runtime_error("FileTape::create: cannot open file after creation: " + path);

    return FileTape(path, config, std::move(file), 0);
}

FileTape::FileTape(std::string path, TapeConfig config, std::fstream file, size_t size) noexcept
    : path_(std::move(path))
    , config_(config)
    , file_(std::move(file))
    , position_(0)
    , size_(size)
{}

int32_t FileTape::read() {
    applyDelay(config_.read_delay_ms);
    seekToCurrentPosition();
    int32_t value = 0;
    file_.read(reinterpret_cast<char*>(&value), sizeof(int32_t));
    if (!file_)
        throw std::runtime_error("FileTape::read: I/O error at position " +
                                 std::to_string(position_) + " in " + path_);
    return value;
}

void FileTape::write(int32_t value) {
    applyDelay(config_.write_delay_ms);
    seekToCurrentPosition();
    file_.write(reinterpret_cast<const char*>(&value), sizeof(int32_t));
    if (!file_)
        throw std::runtime_error("FileTape::write: I/O error at position " +
                                 std::to_string(position_) + " in " + path_);
    file_.flush();
    if (position_ >= size_)
        size_ = position_ + 1;
}

bool FileTape::moveForward() noexcept {
    applyDelay(config_.shift_delay_ms);
    ++position_;
    return true;
}

bool FileTape::moveBackward() noexcept {
    applyDelay(config_.shift_delay_ms);
    if (position_ == 0) return false;
    --position_;
    return true;
}

void FileTape::rewind() noexcept {
    applyDelay(config_.rewind_delay_ms);
    position_ = 0;
}

bool FileTape::isEnd() const noexcept {
    return position_ >= size_;
}

size_t FileTape::size() const noexcept {
    return size_;
}

size_t FileTape::position() const noexcept {
    return position_;
}

void FileTape::seekToCurrentPosition() noexcept {
    auto offset = static_cast<std::streamoff>(position_ * sizeof(int32_t));
    file_.seekg(offset);
    file_.seekp(offset);
}

void FileTape::applyDelay(int ms) noexcept {
    if (ms > 0)
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

}
