#include <Soulpch.h>
#include <Soul/Project/ProjectManager.h>
#include <Soul/Core/Platform.h>
#include <Soul/VFS/PhysicalBackend.h>

namespace fs = std::filesystem;

namespace Soul
{
    // ==========================================================================================
    // Listener registry
    // ==========================================================================================

    namespace Detail
    {
        struct ListenerRegistry
        {
            std::mutex mutex;
            std::vector<std::pair<std::uint64_t, ProjectListener>> listeners;
            std::uint64_t nextId = 1;
        };
    }

    ProjectListenerHandle::ProjectListenerHandle(ProjectListenerHandle&& other) noexcept
        : m_Registry(std::move(other.m_Registry)), m_Id(other.m_Id)
    {
        other.m_Registry.reset();
        other.m_Id = 0;
    }

    ProjectListenerHandle& ProjectListenerHandle::operator=(ProjectListenerHandle&& other) noexcept
    {
        if (this != &other)
        {
            Reset();
            m_Registry = std::move(other.m_Registry);
            m_Id = other.m_Id;
            other.m_Registry.reset();
            other.m_Id = 0;
        }
        return *this;
    }

    ProjectListenerHandle::~ProjectListenerHandle()
    {
        Reset();
    }

    void ProjectListenerHandle::Reset()
    {
        if (auto registry = m_Registry.lock())
        {
            std::lock_guard lock(registry->mutex);
            std::erase_if(registry->listeners, [&](const auto& item) { return item.first == m_Id; });
        }
        m_Registry.reset();
        m_Id = 0;
    }

    // ==========================================================================================
    // Loading helpers (no side effects on the active project)
    // ==========================================================================================

    namespace
    {
        struct TransitionGuard
        {
            explicit TransitionGuard(bool& flag) : m_Flag(flag) { m_Flag = true; }
            ~TransitionGuard() { m_Flag = false; }
            bool& m_Flag;
        };

        std::string ToLower(std::string text)
        {
            std::transform(text.begin(), text.end(), text.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return text;
        }

        std::string BytesToText(const Bytes& data)
        {
            std::size_t offset = 0;
            if (data.size() >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF)
                offset = 3;
            return std::string(reinterpret_cast<const char*>(data.data()) + offset, data.size() - offset);
        }

        struct LoadedDescriptor
        {
            ProjectDescriptor descriptor;
            Ref<PhysicalBackend> backend; // rooted at the project directory
            fs::path descriptorPath;                  // canonical root / file name
            std::string fileName;
        };

        Result<LoadedDescriptor> LoadDescriptor(const fs::path& descriptorPathInput)
        {
            if (descriptorPathInput.empty())
                return MakeError(ErrorCode::InvalidArgument, "project path is empty");

            std::error_code ec;
            const fs::path absolute = fs::absolute(descriptorPathInput, ec).lexically_normal();
            if (ec)
                return MakeError(ErrorCode::InvalidArgument, "cannot resolve project path: " + ec.message());

            const std::string fileName = PathToUtf8(absolute.filename());
            if (ToLower(PathToUtf8(absolute.extension())) != kProjectFileExtension)
                return MakeError(ErrorCode::InvalidProject,
                    "'" + fileName + "' is not a " + std::string(kProjectFileExtension) + " file");

            auto backend = PhysicalBackend::Create(absolute.parent_path());
            if (!backend)
                return MakeError(backend.GetError().code, "project folder is not accessible: " + backend.GetError().message);

            auto info = backend.Value()->Stat(fileName);
            if (!info)
                return MakeError(info.GetError().code, "project descriptor not found: " + info.GetError().message);
            if (info.Value().isDirectory)
                return MakeError(ErrorCode::InvalidProject, "'" + fileName + "' is a directory, not a project file");

            auto bytes = ReadAllBytes(*backend.Value(), fileName);
            if (!bytes)
                return bytes.GetError();

            auto descriptor = ProjectDescriptor::Parse(BytesToText(bytes.Value()));
            if (!descriptor)
                return descriptor.GetError();

            LoadedDescriptor loaded;
            loaded.descriptor = std::move(descriptor.Value());
            loaded.descriptorPath = backend.Value()->GetRoot() / absolute.filename();
            loaded.fileName = fileName;
            loaded.backend = std::move(backend.Value());
            return loaded;
        }

        struct PreparedProject
        {
            ProjectDescriptor descriptor;
            ProjectSettings settings;
            fs::path rootDirectory;
            fs::path descriptorPath;
            Ref<PhysicalBackend> projectBackend;
            Ref<PhysicalBackend> cacheBackend;
        };

        // Everything that can fail when opening a project, done BEFORE the active project is touched.
        Result<PreparedProject> PrepareProject(const fs::path& descriptorPath)
        {
            auto loaded = LoadDescriptor(descriptorPath);
            if (!loaded)
                return loaded.GetError();

            PhysicalBackend& root = *loaded.Value().backend;
            const ProjectDescriptor& descriptor = loaded.Value().descriptor;
            const ProjectDirectories& dirs = descriptor.directories;

            // Required directories: a project without them is damaged.
            for (const auto& [label, dir] : { std::pair{ "Assets", &dirs.assets }, std::pair{ "Config", &dirs.config } })
            {
                auto info = root.Stat(*dir);
                if (!info || !info.Value().isDirectory)
                    return MakeError(ErrorCode::InvalidProject,
                        std::string("required ") + label + " directory '" + *dir + "' is missing");
            }

            // Optional directories are typically git-ignored and absent after a clone: recreate them.
            for (const std::string* dir : { &dirs.source, &dirs.build, &dirs.cache })
            {
                if (Status created = root.CreateDirectories(*dir); !created)
                    return MakeError(created.GetError().code, "cannot prepare directory '" + *dir + "': " + created.GetError().message);
            }

            // Settings: missing file = defaults, malformed file = error.
            ProjectSettings settings = ProjectSettings::CreateDefault(descriptor.name);
            const std::string settingsPath = dirs.config + "/" + std::string(kProjectSettingsFileName);
            auto settingsInfo = root.Stat(settingsPath);
            if (settingsInfo)
            {
                auto bytes = ReadAllBytes(root, settingsPath);
                if (!bytes)
                    return bytes.GetError();
                auto parsed = ProjectSettings::Parse(BytesToText(bytes.Value()));
                if (!parsed)
                    return MakeError(parsed.GetError().code, "invalid " + settingsPath + ": " + parsed.GetError().message);
                settings = std::move(parsed.Value());
            }
            else if (settingsInfo.GetError().code != ErrorCode::NotFound)
            {
                return settingsInfo.GetError();
            }

            auto cachePhysical = root.GetPhysicalPath(dirs.cache);
            if (!cachePhysical)
                return MakeError(ErrorCode::AccessDenied, "cache directory '" + dirs.cache + "' is outside of the project");
            auto cacheBackend = PhysicalBackend::Create(*cachePhysical);
            if (!cacheBackend)
                return cacheBackend.GetError();

            PreparedProject prepared;
            prepared.settings = std::move(settings);
            prepared.rootDirectory = root.GetRoot();
            prepared.descriptorPath = loaded.Value().descriptorPath;
            prepared.cacheBackend = std::move(cacheBackend.Value());
            prepared.projectBackend = std::move(loaded.Value().backend);
            prepared.descriptor = std::move(loaded.Value().descriptor);
            return prepared;
        }
    }

    // ==========================================================================================
    // ProjectManager
    // ==========================================================================================

    ProjectManager::ProjectManager(Vfs& vfs)
        : m_Vfs(vfs)
        , m_Recent(vfs)
        , m_Listeners(std::make_shared<Detail::ListenerRegistry>())
    {
    }

    ProjectManager::~ProjectManager()
    {
        (void)CloseProject();
    }

    Status ProjectManager::ValidateProjectName(std::string_view name)
    {
        if (name.empty())
            return MakeError(ErrorCode::InvalidArgument, "project name is empty");
        if (name.size() > 64)
            return MakeError(ErrorCode::InvalidArgument, "project name is longer than 64 characters");

        for (const char c : name)
        {
            const unsigned char u = static_cast<unsigned char>(c);
            const bool allowed = std::isalnum(u) || c == ' ' || c == '_' || c == '-' || c == '.' || u >= 0x80;
            if (!allowed)
                return MakeError(ErrorCode::InvalidArgument,
                    std::string("project name contains the invalid character '") + c + "' (use letters, digits, space, '_', '-', '.')");
        }

        if (name.front() == ' ' || name.front() == '.' || name.back() == ' ' || name.back() == '.')
            return MakeError(ErrorCode::InvalidArgument, "project name may not start or end with a space or '.'");

        // Windows device names would make an unusable file name on that platform.
        std::string stem = ToLower(std::string(name.substr(0, name.find('.'))));
        const bool reserved = stem == "con" || stem == "prn" || stem == "aux" || stem == "nul" ||
            (stem.size() == 4 && (stem.rfind("com", 0) == 0 || stem.rfind("lpt", 0) == 0) && std::isdigit(static_cast<unsigned char>(stem[3])));
        if (reserved)
            return MakeError(ErrorCode::InvalidArgument, "project name is a reserved system name");
        return {};
    }

    std::string ProjectManager::GetDescriptorFileName(std::string_view projectName)
    {
        return std::string(projectName) + std::string(kProjectFileExtension);
    }

    // ---- Create -------------------------------------------------------------------------------

    Result<fs::path> ProjectManager::CreateProject(const fs::path& rootDirectory, std::string_view name)
    {
        if (Status valid = ValidateProjectName(name); !valid)
            return valid.GetError();
        if (rootDirectory.empty())
            return MakeError(ErrorCode::InvalidArgument, "project location is empty");

        std::error_code ec;
        fs::path root = fs::absolute(rootDirectory, ec).lexically_normal();
        if (ec)
            return MakeError(ErrorCode::InvalidArgument, "cannot resolve project location: " + ec.message());
        if (!root.has_filename())
            root = root.parent_path(); // strip a trailing separator

        const bool rootExisted = fs::exists(root, ec);
        if (rootExisted)
        {
            if (!fs::is_directory(root, ec))
                return MakeError(ErrorCode::NotADirectory, "'" + PathToUtf8(root) + "' exists and is not a directory");
            if (fs::directory_iterator(root, ec) != fs::directory_iterator())
                return MakeError(ErrorCode::AlreadyExists, "'" + PathToUtf8(root) + "' is not empty");
        }

        // Remember the top-most directory we are about to create, so a failure can remove exactly what we made.
        fs::path firstCreated;
        if (!rootExisted)
        {
            for (fs::path probe = root; !probe.empty() && !fs::exists(probe, ec); probe = probe.parent_path())
                firstCreated = probe;
        }

        auto backend = PhysicalBackend::Create(root, /*createIfMissing*/ true);
        if (!backend)
            return backend.GetError();
        PhysicalBackend& disk = *backend.Value();

        auto rollback = [&]
            {
                std::error_code ignore;
                if (!rootExisted)
                {
                    fs::remove_all(firstCreated, ignore);
                }
                else if (auto entries = disk.Enumerate("", false))
                {
                    for (const BackendEntry& entry : entries.Value())
                        (void)disk.Remove(entry.path, true);
                }
            };

        auto build = [&]() -> Result<fs::path>
            {
                ProjectDescriptor descriptor;
                descriptor.name = std::string(name);
                descriptor.UUID = UUID::Generate();
                if (Status valid = descriptor.Validate(); !valid)
                    return valid.GetError();
                const ProjectDirectories& dirs = descriptor.directories;

                for (const char* sub : { "Models", "Textures", "Materials", "Audio", "Scenes" })
                {
                    if (Status s = disk.CreateDirectories(dirs.assets + "/" + sub); !s)
                        return s.GetError();
                }
                for (const std::string* dir : { &dirs.config, &dirs.source, &dirs.cache, &dirs.build })
                {
                    if (Status s = disk.CreateDirectories(*dir); !s)
                        return s.GetError();
                }

                const std::string fileName = GetDescriptorFileName(name);
                const std::string descriptorText = descriptor.Serialize();
                if (Status s = WriteAllBytes(disk, fileName, descriptorText.data(), descriptorText.size(), true); !s)
                    return s.GetError();

                const std::string settingsText = ProjectSettings::CreateDefault(name).Serialize();
                if (Status s = WriteAllBytes(disk, dirs.config + "/" + std::string(kProjectSettingsFileName),
                    settingsText.data(), settingsText.size(), true); !s)
                    return s.GetError();

                const std::string ignoreText = dirs.cache + "/\n" + dirs.build + "/\n";
                if (Status s = WriteAllBytes(disk, ".gitignore", ignoreText.data(), ignoreText.size(), true); !s)
                    return s.GetError();

                // Prove the result is openable before declaring success.
                const fs::path descriptorPath = disk.GetRoot() / PathFromUtf8(fileName);
                auto verified = PrepareProject(descriptorPath);
                if (!verified)
                    return MakeError(verified.GetError().code, "created project failed validation: " + verified.GetError().message);
                return descriptorPath;
            };

        auto result = build();
        if (!result)
            rollback();
        return result;
    }

    // ---- Inspect ------------------------------------------------------------------------------

    Result<ProjectInfo> ProjectManager::InspectProject(const fs::path& descriptorPath) const
    {
        auto loaded = LoadDescriptor(descriptorPath);
        if (!loaded)
            return loaded.GetError();

        ProjectInfo info;
        info.rootDirectory = loaded.Value().backend->GetRoot();
        info.descriptorPath = loaded.Value().descriptorPath;
        info.descriptor = std::move(loaded.Value().descriptor);
        return info;
    }

    // ---- Open / Switch ------------------------------------------------------------------------

    Result<Ref<const ProjectContext>> ProjectManager::OpenProject(const fs::path& descriptorPath)
    {
        if (m_Transitioning)
            return MakeError(ErrorCode::InvalidState, "a project transition is already in progress (called from a project listener?)");
        TransitionGuard guard(m_Transitioning);

        // 1. Prepare: validate and load everything. The active project is not touched, so any failure here
        //    leaves the engine exactly as it was.
        auto prepared = PrepareProject(descriptorPath);
        if (!prepared)
            return prepared.GetError();

        // 2. Make sure mounting cannot fail half-way through a switch.
        const Ref<const ProjectContext> previous = GetActiveProject();
        if (!previous && (m_Vfs.IsMounted(MountNames::Project) || m_Vfs.IsMounted(MountNames::Cache)))
            return MakeError(ErrorCode::MountExists,
                "'project://' or 'cache://' is already mounted by someone else; these mounts belong to the ProjectManager");

        // 3. Close the current project (events + unmount). This is the "switch" half.
        if (previous)
        {
            if (Status closed = CloseActive(previous); !closed)
                return closed.GetError();
        }

        // 4. Mount the new project and make it active.
        if (Status s = m_Vfs.Mount(MountNames::Project, prepared.Value().projectBackend); !s)
            return s.GetError();
        if (Status s = m_Vfs.Mount(MountNames::Cache, prepared.Value().cacheBackend); !s)
        {
            (void)m_Vfs.Unmount(MountNames::Project);
            return s.GetError();
        }

        PreparedProject& p = prepared.Value();
        auto context = std::make_shared<const ProjectContext>(
            std::move(p.descriptor), std::move(p.settings), std::move(p.rootDirectory), std::move(p.descriptorPath), ++m_SessionCounter);
        {
            std::lock_guard lock(m_ActiveMutex);
            m_Active = context;
        }

        UpdateRecentProjects(*context);

        // 5. Announce.
        Dispatch(&ProjectListener::onOpened, *context);
        return context;
    }

    // ---- Close --------------------------------------------------------------------------------

    Status ProjectManager::CloseProject()
    {
        if (m_Transitioning)
            return MakeError(ErrorCode::InvalidState, "a project transition is already in progress (called from a project listener?)");
        TransitionGuard guard(m_Transitioning);

        const Ref<const ProjectContext> active = GetActiveProject();
        if (!active)
            return {};
        return CloseActive(active);
    }

    Status ProjectManager::CloseActive(const Ref<const ProjectContext>& active)
    {
        // Mounts are still valid while onClosing runs, so listeners can save and flush.
        Dispatch(&ProjectListener::onClosing, *active);

        Status result;
        for (const std::string_view mount : { MountNames::Project, MountNames::Cache })
        {
            if (Status unmounted = m_Vfs.Unmount(mount); !unmounted && result)
                result = unmounted;
        }
        {
            std::lock_guard lock(m_ActiveMutex);
            m_Active.reset();
        }

        Dispatch(&ProjectListener::onClosed, *active);
        return result;
    }

    // ---- Active project ------------------------------------------------------------------------

    bool ProjectManager::HasActiveProject() const
    {
        std::lock_guard lock(m_ActiveMutex);
        return m_Active != nullptr;
    }

    Ref<const ProjectContext> ProjectManager::GetActiveProject() const
    {
        std::lock_guard lock(m_ActiveMutex);
        return m_Active;
    }

    Status ProjectManager::UpdateSettings(const ProjectSettings& settings)
    {
        if (m_Transitioning)
            return MakeError(ErrorCode::InvalidState, "a project transition is already in progress (called from a project listener?)");
        TransitionGuard guard(m_Transitioning);

        const Ref<const ProjectContext> active = GetActiveProject();
        if (!active)
            return MakeError(ErrorCode::InvalidState, "no project is open");
        if (Status valid = settings.Validate(); !valid)
            return valid;

        const VirtualPath file = active->GetConfigPath() / kProjectSettingsFileName;
        if (Status written = m_Vfs.WriteAllText(file, settings.Serialize()); !written)
            return written;

        auto updated = std::make_shared<const ProjectContext>(
            active->GetDescriptor(), settings, active->GetRootDirectory(), active->GetDescriptorPath(), active->GetSessionId());
        {
            std::lock_guard lock(m_ActiveMutex);
            m_Active = updated;
        }
        Dispatch(&ProjectListener::onSettingsChanged, *updated);
        return {};
    }

    // ---- Events -------------------------------------------------------------------------------

    ProjectListenerHandle ProjectManager::Subscribe(ProjectListener listener)
    {
        ProjectListenerHandle handle;
        std::lock_guard lock(m_Listeners->mutex);
        handle.m_Id = m_Listeners->nextId++;
        handle.m_Registry = m_Listeners;
        m_Listeners->listeners.emplace_back(handle.m_Id, std::move(listener));
        return handle;
    }

    void ProjectManager::Dispatch(ProjectEventFn ProjectListener::* event, const ProjectContext& context) const
    {
        // Copy under the lock, invoke outside it: listeners may unsubscribe (or subscribe) from inside a callback.
        std::vector<ProjectEventFn> callbacks;
        {
            std::lock_guard lock(m_Listeners->mutex);
            for (const auto& [id, listener] : m_Listeners->listeners)
            {
                if (listener.*event)
                    callbacks.push_back(listener.*event);
            }
        }
        for (const ProjectEventFn& callback : callbacks)
            callback(context);
    }

    // ---- Recent projects / warnings --------------------------------------------------------------

    void ProjectManager::UpdateRecentProjects(const ProjectContext& context)
    {
        if (!m_Vfs.IsMounted(MountNames::User))
        {
            m_Warnings.push_back("recent projects were not updated: 'user://' is not mounted");
            return;
        }

        if (!m_Recent.IsLoaded())
        {
            if (Status loaded = m_Recent.Load(); !loaded)
                m_Warnings.push_back("could not load the recent projects list: " + loaded.GetError().message);
        }

        m_Recent.Add(PathToUtf8(context.GetDescriptorPath()), context.GetName(), context.GetUUID().ToString());
        if (Status saved = m_Recent.Save(); !saved)
            m_Warnings.push_back("could not save the recent projects list: " + saved.GetError().message);
    }

    std::vector<std::string> ProjectManager::TakeWarnings()
    {
        return std::exchange(m_Warnings, {});
    }
}
