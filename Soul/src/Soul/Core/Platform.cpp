#include <Soulpch.h>
#include <Soul/Core/Platform.h>

namespace Soul
{
    std::string PathToUtf8(const std::filesystem::path& path)
    {
        const std::u8string text = path.generic_u8string();
        return std::string(reinterpret_cast<const char*>(text.data()), text.size());
    }

    std::filesystem::path PathFromUtf8(std::string_view text)
    {
        return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(text.data()), text.size()));
    }

    namespace
    {
        std::string GetEnv(const char* name)
        {
#if defined(_WIN32)
            char* buffer = nullptr;
            std::size_t size = 0;
            std::string value;
            if (_dupenv_s(&buffer, &size, name) == 0 && buffer)
            {
                value = buffer;
                std::free(buffer);
            }
            return value;
#else
            const char* value = std::getenv(name);
            return value ? value : "";
#endif
        }
    }

    std::filesystem::path GetUserDataDirectory()
    {
#if defined(_WIN32)
        const std::string appData = GetEnv("APPDATA");
        if (!appData.empty())
            return PathFromUtf8(appData) / "Soul";
#else
        const std::string xdg = GetEnv("XDG_CONFIG_HOME");
        if (!xdg.empty())
            return PathFromUtf8(xdg) / "Soul";

        const std::string home = GetEnv("HOME");
        if (!home.empty())
            return PathFromUtf8(home) / ".config" / "Soul";
#endif
        return {};
    }
}
