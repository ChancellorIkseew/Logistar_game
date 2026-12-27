#include "io.hpp"
//
#include <fstream>
#include "engine/debug/logger.hpp"

static debug::Logger logger("io");
namespace fs = std::filesystem;

template<class Buffer>
static Buffer readFile(const fs::path& path, const io::Log log) {
    std::error_code errCode;
    if (!fs::exists(path, errCode) || !fs::is_regular_file(path, errCode)) {
        if (!errCode.value())
            logger.error("File does not exist or is not regular: '{}'", path.string());
        else
            logger.error("Failed to check file: '{}', {}", path.string(), errCode.message());
        return Buffer();
    }
    //
    std::ifstream fin(path, std::ios::binary | std::ios::ate);
    if (!fin.is_open()) {
        logger.error("Failed to open to read file: {}", path.string());
        return Buffer();
    }
    //
    const auto size = fin.tellg();
    if (size <= 0) {
        logger.warning("File is empty: {}", path.string());
        return Buffer();
    }
    
    Buffer buffer;
    buffer.resize(static_cast<size_t>(size));
    fin.seekg(0, std::ios::beg);
    fin.read(reinterpret_cast<char*>(buffer.data()), size);
    if (log == io::Log::error_and_success)
        logger.info("Read file: {}", path.string());
    return buffer;
}

static bool writeFile(const fs::path& path, const void* data, const size_t size, const io::Log log) {
    std::ofstream fout(path, std::ios::binary);
    if (!fout.is_open()) {
        logger.error("Failed to open to write file: '{}'", path.string());
        return false;
    }
    //
    if (size > 0)
        fout.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
    //
    if (!fout.good()) {
        logger.error("Failed to write file: '{}'", path.string());
        return false;
    }
    //
    if (log == io::Log::error_and_success)
        logger.info("Written file: '{}'", path.string());
    return true;
}

std::string io::readTextFile(const fs::path& path, const Log log) {
    std::string buffer = readFile<std::string>(path, log);
    if (buffer.starts_with("\xEF\xBB\xBF"))
        buffer.erase(0, 3);
    std::erase(buffer, '\r'); // for windows files open on other OS
    return buffer;
}
std::vector<uint8_t> io::readBinFile(const fs::path& path, const Log log) {
    return readFile<std::vector<uint8_t>>(path, log);
}
bool io::writeTextFile(const fs::path& path, const std::string_view text, const Log log) {
    return writeFile(path, text.data(), text.size(), log);
}
bool io::writeBinFile(const fs::path& path, const std::span<const uint8_t> blob, const Log log) {
    return writeFile(path, blob.data(), blob.size(), log);
}
