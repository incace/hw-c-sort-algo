#pragma once

#include "ITape.h"
#include "TapeConfig.h"

#include <fstream>
#include <string>

namespace tape_sort {

class FileTape final : public ITape {
public:
    FileTape(const std::string& path, const TapeConfig& config);
    static FileTape create(const std::string& path, const TapeConfig& config);

    ~FileTape() override = default;

    FileTape(const FileTape&)            = delete;
    FileTape& operator=(const FileTape&) = delete;

    FileTape(FileTape&&)            = default;
    FileTape& operator=(FileTape&&) = default;

    int32_t read()                    override;
    void    write(int32_t value)      override;
    bool    moveForward()    noexcept override;
    bool    moveBackward()   noexcept override;
    void    rewind()         noexcept override;
    bool    isEnd()    const noexcept override;
    size_t  size()     const noexcept override;
    size_t  position() const noexcept override;

    const std::string& path() const noexcept { return path_; }

private:
    FileTape(std::string path, TapeConfig config, std::fstream file, size_t size) noexcept;

    void seekToCurrentPosition() noexcept;
    static void applyDelay(int ms) noexcept;

    std::string  path_;
    TapeConfig   config_;
    std::fstream file_;
    size_t       position_ = 0;
    size_t       size_     = 0;
};

}
