#pragma once
#include <Soulpch.h>
#include <Soul/Core/Result.h>
#include <Soul/Project/ProjectContext.h>
#include <Soul/Project/ProjectDescriptor.h>
#include <Soul/Project/ProjectSettings.h>
#include <Soul/Project/RecentProjects.h>
#include <Soul/VFS/Vfs.h>



namespace Soul
{
    // read-only
    struct ProjectInfo
    {
        ProjectDescriptor descriptor;
        std::filesystem::path rootDirectory;
        std::filesystem::path descriptorPath;
    };


    using ProjectEventFn = std::function<void(const ProjectContext&)>;
    struct ProjectListener
    {
        ProjectEventFn onOpened;
        ProjectEventFn onClosing;
        ProjectEventFn onClosed;
        ProjectEventFn onSettingsChanged;
    };

    namespace Detail { struct ListenerRegistry; }

    class ProjectListenerHandle
    {
    public:
        ProjectListenerHandle() = default;
        ProjectListenerHandle(const ProjectListenerHandle&) = delete;
        ProjectListenerHandle& operator=(const ProjectListenerHandle&) = delete;
        ProjectListenerHandle(ProjectListenerHandle&& other) noexcept;
        ProjectListenerHandle& operator=(ProjectListenerHandle&& other) noexcept;
        ~ProjectListenerHandle();

        void Reset();

    private:
        friend class ProjectManager;
        std::weak_ptr<Detail::ListenerRegistry> m_Registry;
        std::uint64_t m_Id = 0;
    };

    class ProjectManager
    {
    public:
        explicit ProjectManager(Vfs& vfs);
        ~ProjectManager(); 
        ProjectManager(const ProjectManager&) = delete;
        ProjectManager& operator=(const ProjectManager&) = delete;


        Result<std::filesystem::path> CreateProject(const std::filesystem::path& rootDirectory, std::string_view name);

        Result<ProjectInfo> InspectProject(const std::filesystem::path& descriptorPath) const;

        Result<Ref<const ProjectContext>> OpenProject(const std::filesystem::path& descriptorPath);

        Status CloseProject();

        bool HasActiveProject() const;
        Ref<const ProjectContext> GetActiveProject() const;

        Status UpdateSettings(const ProjectSettings& settings);

        [[nodiscard]] ProjectListenerHandle Subscribe(ProjectListener listener);

        RecentProjects& GetRecentProjects() { return m_Recent; }
        const RecentProjects& GetRecentProjects() const { return m_Recent; }

        std::vector<std::string> TakeWarnings();

        static Status ValidateProjectName(std::string_view name);
        static std::string GetDescriptorFileName(std::string_view projectName);

    private:
        Status CloseActive(const Ref<const ProjectContext>& active);
        void Dispatch(ProjectEventFn ProjectListener::* event, const ProjectContext& context) const;
        void UpdateRecentProjects(const ProjectContext& context);

        Vfs& m_Vfs;
        RecentProjects m_Recent;
        Ref<Detail::ListenerRegistry> m_Listeners;

        mutable std::mutex m_ActiveMutex;
        Ref<const ProjectContext> m_Active;

        std::uint64_t m_SessionCounter = 0;
        bool m_Transitioning = false;
        std::vector<std::string> m_Warnings;
    };
}
