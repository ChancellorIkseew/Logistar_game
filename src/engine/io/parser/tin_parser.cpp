#include "tin_parser.hpp"
//
#include "engine/debug/logger.hpp"
#include "string_util.hpp"

static debug::Logger logger("tin_parser");

std::string tin::writeToString(const Data& data) {
    std::string text;
    text.reserve(data.size() * 32);
    for (const auto& [key, value] : data) {
        text += std::format("{}={}\n", key, value);
    }
    return text;
}

tin::Data tin::readFromString(std::string_view text) {
    tin::Data data;
    while (!text.empty()) {
        const auto line = string_util::getLine(text);
        if (line.empty() || line.starts_with('#'))
            continue;
        const size_t eqv = line.find('=');
        if (eqv == std::string_view::npos)
            continue;
        const auto key   = line.substr(0, eqv);
        const auto value = line.substr(eqv + 1);
        data.emplace(std::string(key), std::string(value));
    }
    return data;
}

void tin::write(const fs::path& path, const Data& data, const io::Log log) {
    const std::string text = writeToString(data);
    io::writeTextFile(path, text, log);
}

tin::Data tin::read(const fs::path& path, const io::Log log) {
    const std::string text = io::readTextFile(path, log);
    const Data data = readFromString(text);
    if (log == io::Log::error_and_success)
        logger.info("Parsed file: {}", path.string());
    return data;
}

std::vector<std::string> tin::Data::getList(const std::string& key) const {
    std::vector<std::string> list;
    if (!data.contains(key))
        return list;
    std::string_view text = data.at(key);
    while (!text.empty()) {
        list.push_back(std::string(string_util::getLine(text, ',')));
    }
    return list;
}
