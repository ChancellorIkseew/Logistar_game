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
static std::string utcOffset = "";
static std::chrono::seconds tzOffset(0);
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

    const auto now = std::chrono::floor<std::chrono::milliseconds>(
        std::chrono::system_clock::now() + tzOffset);
    std::string finalString = std::format("[{}] {:%Y/%m/%d %T}{} [{:>20}] {}",
        levelTag, now, utcOffset, name, message);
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
    const auto now = std::chrono::system_clock::now();
    try {
        tzOffset = std::chrono::current_zone()->get_info(now).offset;
        const auto totalMinutes = std::chrono::duration_cast<std::chrono::minutes>(tzOffset).count();
        const int hours = static_cast<int>(totalMinutes / 60);
        const int mins = static_cast<int>(std::abs(totalMinutes % 60));
        utcOffset = std::format("{:+03d}{:02d}", hours, mins);
    }
    catch (...) {
        tzOffset = std::chrono::seconds(0);
        utcOffset = "+0000";
        Logger logger("logger_init");
        logger.error("failed to get timezone, falling back to UTC");
    }
}

void Logger::setConsoleVisible(const bool flag) {
    std::lock_guard lock(mutex);
    debug::setConsoleVisible(flag);
    consoleAvailable = debug::isConsoleAvailable();
}
