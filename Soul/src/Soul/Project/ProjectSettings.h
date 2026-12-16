#pragma once
#include <Soulpch.h>
#include <Soul/Core/Result.h>

namespace Soul
{
    inline constexpr int kProjectSettingsFormatVersion = 1;
    inline constexpr std::string_view kProjectSettingsFileName = "ProjectSettings.json";

    struct WindowSettings
    {
        std::string title;
        int width = 1280;
        int height = 720;
        bool fullscreen = false;
    };

  
    struct ProjectSettings
    {
        WindowSettings window;
        bool vsync = true;
        int targetFrameRate = 0;

        static ProjectSettings CreateDefault(std::string_view projectName);
        static Result<ProjectSettings> Parse(std::string_view json);
        std::string Serialize() const;
        Status Validate() const;
    };
}
