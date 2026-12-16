#include <Soulpch.h>
#include <Soul/Project/ProjectSettings.h>
#include <nlohmann/json.hpp>

namespace Soul
{
    ProjectSettings ProjectSettings::CreateDefault(std::string_view projectName)
    {
        ProjectSettings settings;
        settings.window.title = std::string(projectName);
        return settings;
    }

    Status ProjectSettings::Validate() const
    {
        if (window.width <= 0 || window.width > 16384 || window.height <= 0 || window.height > 16384)
            return MakeError(ErrorCode::InvalidProject, "window size must be between 1 and 16384");
        if (targetFrameRate < 0 || targetFrameRate > 1000)
            return MakeError(ErrorCode::InvalidProject, "targetFrameRate must be between 0 and 1000");
        return {};
    }

    Result<ProjectSettings> ProjectSettings::Parse(std::string_view text)
    {
        using nlohmann::json;
        const json root = json::parse(text.begin(), text.end(), nullptr, /*allow_exceptions*/ false);
        if (root.is_discarded() || !root.is_object())
            return MakeError(ErrorCode::ParseError, "project settings are not a valid JSON object");

        const int version = root.value("formatVersion", 0);
        if (version < 1)
            return MakeError(ErrorCode::InvalidProject, "project settings have no valid formatVersion");
        if (version > kProjectSettingsFormatVersion)
            return MakeError(ErrorCode::UnsupportedVersion,
                "project settings use format version " + std::to_string(version) + " which is newer than this engine supports (" +
                std::to_string(kProjectSettingsFormatVersion) + ")");

        ProjectSettings settings;
        try
        {
            settings.vsync = root.value("vsync", settings.vsync);
            settings.targetFrameRate = root.value("targetFrameRate", settings.targetFrameRate);

            if (const auto window = root.find("window"); window != root.end() && window->is_object())
            {
                settings.window.title = window->value("title", settings.window.title);
                settings.window.width = window->value("width", settings.window.width);
                settings.window.height = window->value("height", settings.window.height);
                settings.window.fullscreen = window->value("fullscreen", settings.window.fullscreen);
            }
        }
        catch (const nlohmann::json::exception& e) 
        {
            return MakeError(ErrorCode::ParseError, std::string("project settings have an invalid field: ") + e.what());
        }

        if (Status valid = settings.Validate(); !valid)
            return valid.GetError();
        return settings;
    }

    std::string ProjectSettings::Serialize() const
    {
        nlohmann::json root;
        root["formatVersion"] = kProjectSettingsFormatVersion;
        root["window"] = {
            { "title", window.title },
            { "width", window.width },
            { "height", window.height },
            { "fullscreen", window.fullscreen }
        };
        root["vsync"] = vsync;
        root["targetFrameRate"] = targetFrameRate;
        return root.dump(4) + "\n";
    }
}
