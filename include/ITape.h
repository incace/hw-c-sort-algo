#pragma once

#include <cstdint>
#include <cstddef>

namespace tape_sort {

class ITape {
public:
    virtual ~ITape() = default;

    virtual int32_t read() = 0;
    virtual void    write(int32_t value) = 0;
    virtual bool    moveForward()  noexcept = 0;
    virtual bool    moveBackward() noexcept = 0;
    virtual void    rewind()       noexcept = 0;
    virtual bool    isEnd()   const noexcept = 0;
    virtual size_t  size()    const noexcept = 0;
    virtual size_t  position() const noexcept = 0;
};

}
