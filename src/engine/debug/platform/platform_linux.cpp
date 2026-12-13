#include "console.hpp"
#include "engine/debug/memory_usage.hpp"
//
#ifdef __linux__
#include <fstream>
#include <string>
#include <unistd.h>

namespace plt = util::platform;

debug::MemoryUsage debug::getMemoryUsage() {
    MemoryUsage memory = {};
    std::ifstream statm("/proc/self/statm");
    if (statm.is_open()) {
        unsigned long vmPages, rssPages;
        statm >> vmPages >> rssPages;
        long pageSizeBytes = sysconf(_SC_PAGE_SIZE);
        //
        memory.usedMB = (rssPages * pageSizeBytes) / 1024 / 1024;
        memory.reservedMB = (vmPages * pageSizeBytes) / 1024 / 1024;
    }
    return memory;
}

void debug::setConsoleVisible(const bool flag) {
    //Not needed on Linux.
}

bool debug::isConsoleAvailable() {
    return isatty(STDOUT_FILENO) == 1;
}

#endif
