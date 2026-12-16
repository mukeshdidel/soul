#pragma once
#include <Soulpch.h>
#include <Soul/Core/UUID.h>
#include <Soul/Project/ProjectDescriptor.h>
#include <Soul/Project/ProjectSettings.h>
#include <Soul/VFS/VirtualPath.h>

namespace Soul
{
    // An immutable snapshot of the active project. This is THE source of truth about "which project is open":
    // systems ask ProjectManager::GetActiveProject() and never keep their own copy of project state.
    //
    // Immutable => freely shareable across threads. A system that holds on to one after the project closed
    // still has valid data; compare GetSessionId() with the manager's current context to detect that.
    //
    // Virtual-path getters are what the rest of the engine should use. The physical getters exist for
    // display (Editor title bar, recent-projects list) and for the ProjectManager itself.
    class ProjectContext
    {
    public:
        ProjectContext(ProjectDescriptor descriptor, ProjectSettings settings,
            std::filesystem::path rootDirectory, std::filesystem::path descriptorPath,
            std::uint64_t sessionId);

        const std::string& GetName() const { return m_Descriptor.name; }
        const std::string& GetVersion() const { return m_Descriptor.version; }
        const UUID& GetUUID() const { return m_Descriptor.UUID; }
        const ProjectDescriptor& GetDescriptor() const { return m_Descriptor; }
        const ProjectSettings& GetSettings() const { return m_Settings; }

        // Unique per OpenProject call (even when the same project is reopened). (UUID, sessionId) identifies
        // one "project session"; use it to key caches and detect stale references after a switch.
        std::uint64_t GetSessionId() const { return m_SessionId; }

        // Physical locations (display / tooling only).
        const std::filesystem::path& GetRootDirectory() const { return m_RootDirectory; }
        const std::filesystem::path& GetDescriptorPath() const { return m_DescriptorPath; }

        // Virtual locations.
        const VirtualPath& GetRootPath() const { return m_Root; }       // project://
        const VirtualPath& GetAssetsPath() const { return m_Assets; }   // project://Assets
        const VirtualPath& GetSourcePath() const { return m_Source; }   // project://Source
        const VirtualPath& GetConfigPath() const { return m_Config; }   // project://Config
        const VirtualPath& GetBuildPath() const { return m_Build; }     // project://Build
        const VirtualPath& GetCachePath() const { return m_Cache; }     // cache:// (the project's Cache directory)

        bool HasStartupScene() const { return m_StartupScene.IsValid(); }
        const VirtualPath& GetStartupScene() const { return m_StartupScene; } // invalid path if none

    private:
        ProjectDescriptor m_Descriptor;
        ProjectSettings m_Settings;
        std::filesystem::path m_RootDirectory;
        std::filesystem::path m_DescriptorPath;
        std::uint64_t m_SessionId;

        VirtualPath m_Root, m_Assets, m_Source, m_Config, m_Build, m_Cache, m_StartupScene;
    };
}
