#pragma once
#include <Soulpch.h>
#include <Soul/Core/Result.h>
#include <Soul/Core/UUID.h>

namespace Soul
{
    // Bump when the .soulproj layout changes in a way older engines cannot read.
    // Older files are upgraded in ProjectDescriptor::Parse (see the migration step there).
    inline constexpr int kProjectFormatVersion = 1;
    inline constexpr std::string_view kProjectFileExtension = ".soulproj";
    inline constexpr std::string_view kEngineVersion = "0.1.0";

    // Project-relative directory names. Relative on purpose: projects stay portable between machines
    // and the descriptor never contains an absolute path.
    struct ProjectDirectories
    {
        std::string assets = "Assets";
        std::string source = "Source";
        std::string config = "Config";
        std::string cache = "Cache";
        std::string build = "Build";
    };

    // The contents of <Name>.soulproj: the project's identity and layout.
    struct ProjectDescriptor
    {
        int formatVersion = kProjectFormatVersion;
        std::string name;
        std::string version = "0.1.0";          // the game's own version
        UUID UUID;                              // stable identity, survives renames and moves
        std::string engineVersion = std::string(kEngineVersion); // engine version that last saved it
        ProjectDirectories directories;
        std::string startupScene;               // "project://Assets/Scenes/Main.scene", empty if none

        static Result<ProjectDescriptor> Parse(std::string_view json);
        std::string Serialize() const;
        Status Validate() const;
    };
}
