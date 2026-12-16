#include <Soulpch.h>
#include <Soul/Project/ProjectContext.h>
#include <Soul/VFS/Vfs.h>

namespace Soul
{
    ProjectContext::ProjectContext(ProjectDescriptor descriptor, ProjectSettings settings,
        std::filesystem::path rootDirectory, std::filesystem::path descriptorPath,
        std::uint64_t sessionId)
        : m_Descriptor(std::move(descriptor))
        , m_Settings(std::move(settings))
        , m_RootDirectory(std::move(rootDirectory))
        , m_DescriptorPath(std::move(descriptorPath))
        , m_SessionId(sessionId)
    {
        // The descriptor was validated before it got here, so these cannot fail; an invalid path would
        // simply stay invalid and be rejected by the Vfs.
        const std::string project(MountNames::Project);
        m_Root = VirtualPath::Make(project, "").ValueOr(VirtualPath());
        m_Assets = VirtualPath::Make(project, m_Descriptor.directories.assets).ValueOr(VirtualPath());
        m_Source = VirtualPath::Make(project, m_Descriptor.directories.source).ValueOr(VirtualPath());
        m_Config = VirtualPath::Make(project, m_Descriptor.directories.config).ValueOr(VirtualPath());
        m_Build = VirtualPath::Make(project, m_Descriptor.directories.build).ValueOr(VirtualPath());
        m_Cache = VirtualPath::Make(MountNames::Cache, "").ValueOr(VirtualPath());

        if (!m_Descriptor.startupScene.empty())
            m_StartupScene = VirtualPath(m_Descriptor.startupScene);
    }
}
