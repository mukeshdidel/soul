#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace Soul
{
    // UTF-8 <-> std::filesystem::path conversions. All engine strings are UTF-8;
    // these avoid the Windows ANSI code-page trap of path(std::string).
    std::string PathToUtf8(const std::filesystem::path& path);
    std::filesystem::path PathFromUtf8(std::string_view text);

    // Per-user writable directory for engine data (e.g. %APPDATA%/Soul or ~/.config/Soul).
    // Returns an empty path if it cannot be determined. Does not create the directory.
    std::filesystem::path GetUserDataDirectory();
}
