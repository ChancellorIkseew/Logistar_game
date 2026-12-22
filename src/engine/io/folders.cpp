#include "folders.hpp"
//
#include "engine/debug/logger.hpp"

namespace fs = std::filesystem;
constexpr std::string_view FS_EXCEPTION = " std::filesystem exception : ";
static debug::Logger logger("io_folders");

bool io::isPathValid(const fs::path& path) noexcept {
    return !path.empty() && path.string().find_first_of(" \t\n\r\f\v\"*?<>|") == std::string::npos;
}

bool io::folderExists(const std::filesystem::path& path) {
    return isPathValid(path) && fs::exists(path) && fs::is_directory(path);
}
bool io::fileExists(const std::filesystem::path& path) {
    return isPathValid(path) && fs::exists(path) && fs::is_regular_file(path);
}

bool io::createOrCheckFolder(const std::filesystem::path& path) {
    if (!isPathValid(path)) {
        logger.error("Failed to create directory. Invalid symbols in path. Path: {}", path.string());
        return false;
    }

    try {
        // If a file with this path exists, but this file is not a directory,
        // "fs::create_directory" will throw an exception.
        if (fs::create_directory(path))
            logger.info("Created directory: {}", path.string());
        else
            logger.info("Directory already exists: {}", path.string());
        return true;
    }
    catch (const fs::filesystem_error& exception) {
        logger.error("Failed to create directory: {}{}{}", path.string(), FS_EXCEPTION, exception.what());
        return false;
    }
}

void io::deleteFolder(const std::filesystem::path& path) {
    if (!folderExists(path)) {
        logger.error("Directory does not exist. Path: {}", path.string());
        return;
    }
    try {
        fs::remove_all(path);
        logger.info("Deleted directory: {}", path.string());
    }
    catch (const fs::filesystem_error& exception) {
        logger.error("Failed to delete directory: {}{}{}", path.string(), FS_EXCEPTION, exception.what());
    }
}

enum class Contents { files, folders };
template <Contents contents, class DirIter>
static std::vector<fs::directory_entry> collect(const fs::path& path) {
    std::vector<fs::directory_entry> files;
    std::error_code ec;
    if (!fs::exists(path, ec) || !fs::is_directory(path, ec)) {
        logger.error("Directory does not exist or inaccessible. Path: {}", path.string());
        return files;
    }
    const auto options = fs::directory_options::skip_permission_denied;
    try {
        for (const auto& entry : DirIter(path, options, ec)) {
            if (ec) {
                logger.warning("Error accessing entry in {}: {}", path.string(), ec.message());
                ec.clear();
                continue;
            }
            if constexpr (contents == Contents::files)
                if (entry.is_regular_file(ec) && !ec) files.push_back(entry);
            if constexpr (contents == Contents::folders)
                if (entry.is_directory(ec) && !ec) files.push_back(entry);
            ec.clear();
        }
    }
    catch (const fs::filesystem_error& e) {
        logger.error("Filesystem exception while scanning {}: {}", path.string(), e.what());
    }
    logger.info("Read directory recursively: {} (found {} files)", path.string(), files.size());
    return files;
}

std::vector<fs::directory_entry> io::getFilesRecursive(const fs::path& path) {
    return collect<Contents::files, fs::recursive_directory_iterator>(path);
}

std::vector<fs::directory_entry> io::getFolders(const fs::path& path) {
    return collect<Contents::folders, fs::directory_iterator>(path);
}
