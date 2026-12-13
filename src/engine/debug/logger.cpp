#include "logger.hpp"
//
#include <chrono>
#include <fstream>
#include <mutex>
#include <print>
#include "platform/console.hpp"

using namespace debug;
constexpr std::string_view CYAN    = "\033[36m"; // [cite: 75]
constexpr std::string_view RED     = "\033[31m"; // [cite: 75]
constexpr std::string_view YELLOW  = "\033[33m"; // [cite: 75]
constexpr std::string_view DEFAULT = "\033[0m";
static std::ofstream fout;
static std::mutex mutex;
static std::string utcOffset = ""; //?
static bool consoleAvailable = false;

void Logger::logFormated(LogLevel level, std::string_view fmt, std::format_args args) const {
    log(level, std::vformat(fmt, args));
}

void Logger::log(LogLevel level, std::string_view message) const {
#ifdef NDEBUG
    if (level == LogLevel::debug) return;
#endif
    char levelTag;
    std::string_view color;
    switch (level) {
    case LogLevel::attention: levelTag = 'A'; color = CYAN;    break;
    case LogLevel::debug:     levelTag = 'D'; color = DEFAULT; break;
    case LogLevel::info:      levelTag = 'I'; color = DEFAULT; break;
    case LogLevel::warning:   levelTag = 'W'; color = YELLOW;  break;
    case LogLevel::error:     levelTag = 'E'; color = RED;     break;
    }

    auto now = std::chrono::system_clock::now();
    auto localNow = std::chrono::zoned_time(std::chrono::current_zone(),
        std::chrono::floor<std::chrono::milliseconds>(now));
    std::string finalString = std::format("[{}] {:%Y/%m/%d %T%z} [{:>20}] {}",
        levelTag, localNow, name, message);
    {
        std::lock_guard lock(mutex);
        if (fout.good())
            fout << finalString << std::endl; // std::endl calls fout.flush() 
        if (consoleAvailable)
            std::println("{}{}{}", color, finalString, DEFAULT);
    }
}

void Logger::init(const std::string& filename) {
    fout.open(filename);
    auto now = std::chrono::system_clock::now();
    try {
        const std::chrono::time_zone* localTimeZone = std::chrono::current_zone();
        const std::chrono::seconds offset = localTimeZone->get_info(now).offset;
        const std::chrono::hours hours = std::chrono::duration_cast<std::chrono::hours>(offset);
        utcOffset = std::format("{:+03d}00", hours.count());
    }
    catch (...) {
        utcOffset = "+0000";
        Logger logger("logger_init");
        logger.error("failed to get timezone");
    }
}

void Logger::setConsoleVisible(const bool flag) {
    std::lock_guard lock(mutex);
    debug::setConsoleVisible(flag);
    consoleAvailable = debug::isConsoleAvailable();
}
