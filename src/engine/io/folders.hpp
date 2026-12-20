#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace io {
    namespace fs = std::filesystem;
    bool isPathValid(const fs::path& path) noexcept;
    bool folderExists(const fs::path& path);
    bool fileExists(const fs::path& path);
    ///@brief Returns true if folder already exists or folder was
    /// successfully created by this function.
    bool createOrCheckFolder(const fs::path& path);
    void deleteFolder(const fs::path& path);
    std::vector<fs::directory_entry> getFilesRecursive(const fs::path& path);
    std::vector<fs::directory_entry> getFoldersRecursive(const fs::path& path);
}
