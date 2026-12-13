#pragma once
#include <cstddef>

namespace debug {
    struct MemoryUsage {
        size_t reservedMB = 0;
        size_t usedMB = 0;
    };
    MemoryUsage getMemoryUsage();
}
