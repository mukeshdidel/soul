#include <Soulpch.h>
#include <Soul/VFS/Vfs.h>
#include <Soul/VFS/PhysicalBackend.h>

namespace Soul
{
    namespace
    {
        constexpr std::string_view kTempSuffix = ".soultmp";

        bool EndsWith(std::string_view text, std::string_view suffix)
        {
            return text.size() >= suffix.size() && text.substr(text.size() - suffix.size()) == suffix;
        }
    }


    Status Vfs::Install(std::string_view name, Ref<StorageBackend> backend, MountOptions options, bool replace)
    {
        if (!VirtualPath::IsValidMountName(name))
            return MakeError(ErrorCode::InvalidMount, "invalid mount name '" + std::string(name) + "'");
        if (!backend)
            return MakeError(ErrorCode::InvalidArgument, "mount '" + std::string(name) + "' has no storage backend");

        const std::string key = VirtualPath::NormalizeMountName(name);

        std::unique_lock lock(m_Mutex);
        const auto existing = m_Mounts.find(key);
        if (!replace && existing != m_Mounts.end())
            return MakeError(ErrorCode::MountExists, "mount '" + key + "' already exists");
        if (replace && existing == m_Mounts.end())
            return MakeError(ErrorCode::MountNotFound, "mount '" + key + "' does not exist");

        MountEntry entry;
        entry.backend = std::move(backend);
        entry.readOnly = options.readOnly;
        entry.generation = m_NextGeneration.fetch_add(1);
        m_Mounts[key] = std::move(entry);
        return {};
    }

    Status Vfs::Mount(std::string_view name, Ref<StorageBackend> backend, MountOptions options)
    {
        return Install(name, std::move(backend), options, /*replace*/ false);
    }

    Status Vfs::Replace(std::string_view name, Ref<StorageBackend> backend, MountOptions options)
    {
        return Install(name, std::move(backend), options, /*replace*/ true);
    }

    Status Vfs::MountDirectory(std::string_view name, const std::filesystem::path& directory, MountOptions options)
    {
        auto backend = PhysicalBackend::Create(directory);
        if (!backend)
            return backend.GetError();
        return Mount(name, std::move(backend.Value()), options);
    }

    Status Vfs::ReplaceDirectory(std::string_view name, const std::filesystem::path& directory, MountOptions options)
    {
        auto backend = PhysicalBackend::Create(directory);
        if (!backend)
            return backend.GetError();
        return Replace(name, std::move(backend.Value()), options);
    }

    Status Vfs::Unmount(std::string_view name)
    {
        const std::string key = VirtualPath::NormalizeMountName(name);
        std::unique_lock lock(m_Mutex);
        if (m_Mounts.erase(key) == 0)
            return MakeError(ErrorCode::MountNotFound, "mount '" + key + "' does not exist");
        return {};
    }

    bool Vfs::IsMounted(std::string_view name) const
    {
        const std::string key = VirtualPath::NormalizeMountName(name);
        std::shared_lock lock(m_Mutex);
        return m_Mounts.contains(key);
    }

    std::optional<MountInfo> Vfs::GetMountInfo(std::string_view name) const
    {
        const std::string key = VirtualPath::NormalizeMountName(name);
        MountEntry entry;
        {
            std::shared_lock lock(m_Mutex);
            const auto it = m_Mounts.find(key);
            if (it == m_Mounts.end())
                return std::nullopt;
            entry = it->second;
        }

        MountInfo info;
        info.name = key;
        info.backendName = std::string(entry.backend->GetName());
        info.readOnly = entry.readOnly;
        info.generation = entry.generation;
        info.physicalRoot = entry.backend->GetPhysicalPath("");
        return info;
    }

    std::vector<MountInfo> Vfs::GetMounts() const
    {
        std::vector<std::string> names;
        {
            std::shared_lock lock(m_Mutex);
            for (const auto& [name, entry] : m_Mounts)
                names.push_back(name);
        }
        std::sort(names.begin(), names.end());

        std::vector<MountInfo> result;
        for (const std::string& name : names)
        {
            if (auto info = GetMountInfo(name)) 
                result.push_back(std::move(*info));
        }
        return result;
    }


    Result<ResolvedPath> Vfs::Resolve(const VirtualPath& path) const
    {
        if (!path.IsValid())
            return MakeError(ErrorCode::InvalidPath, path.GetError().empty() ? "invalid virtual path" : path.GetError());

        ResolvedPath resolved;
        {
            std::shared_lock lock(m_Mutex);
            const auto it = m_Mounts.find(path.GetMount());
            if (it == m_Mounts.end())
                return MakeError(ErrorCode::MountNotFound, "mount '" + path.GetMount() + "' is not registered");
            resolved.backend = it->second.backend;
            resolved.readOnly = it->second.readOnly;
            resolved.generation = it->second.generation;
        }
        resolved.mount = path.GetMount();
        resolved.relativePath = path.GetRelativePath();
        return resolved;
    }

    Result<ResolvedPath> Vfs::ResolveForWrite(const VirtualPath& path) const
    {
        auto resolved = Resolve(path);
        if (!resolved)
            return resolved;
        if (resolved.Value().readOnly)
            return MakeError(ErrorCode::ReadOnly, "mount '" + resolved.Value().mount + "' is read-only");
        return resolved;
    }

    Result<std::filesystem::path> Vfs::GetPhysicalPath(const VirtualPath& path) const
    {
        auto resolved = Resolve(path);
        if (!resolved)
            return resolved.GetError();

        auto physical = resolved.Value().backend->GetPhysicalPath(resolved.Value().relativePath);
        if (!physical)
            return MakeError(ErrorCode::NotSupported, "'" + path.ToString() + "' has no physical location");
        return *physical;
    }


    Result<FileInfo> Vfs::Stat(const VirtualPath& path) const
    {
        auto resolved = Resolve(path);
        if (!resolved)
            return resolved.GetError();
        return resolved.Value().backend->Stat(resolved.Value().relativePath);
    }

    bool Vfs::Exists(const VirtualPath& path) const
    {
        return Stat(path).HasValue();
    }

    bool Vfs::IsFile(const VirtualPath& path) const
    {
        auto info = Stat(path);
        return info && !info.Value().isDirectory;
    }

    bool Vfs::IsDirectory(const VirtualPath& path) const
    {
        auto info = Stat(path);
        return info && info.Value().isDirectory;
    }

    Result<std::uint64_t> Vfs::FileSize(const VirtualPath& path) const
    {
        auto info = Stat(path);
        if (!info)
            return info.GetError();
        if (info.Value().isDirectory)
            return MakeError(ErrorCode::IsADirectory, "'" + path.ToString() + "' is a directory");
        return info.Value().size;
    }

    Result<std::chrono::system_clock::time_point> Vfs::ModificationTime(const VirtualPath& path) const
    {
        auto info = Stat(path);
        if (!info)
            return info.GetError();
        return info.Value().modified;
    }

    Result<Scope<FileStream>> Vfs::Open(const VirtualPath& path, FileMode mode)
    {
        auto resolved = mode == FileMode::Read ? Resolve(path) : ResolveForWrite(path);
        if (!resolved)
            return resolved.GetError();
        return resolved.Value().backend->Open(resolved.Value().relativePath, mode);
    }

    Result<Bytes> Vfs::ReadAllBytes(const VirtualPath& path) const
    {
        auto resolved = Resolve(path);
        if (!resolved)
            return resolved.GetError();
        return Soul::ReadAllBytes(*resolved.Value().backend, resolved.Value().relativePath);
    }

    Result<std::string> Vfs::ReadAllText(const VirtualPath& path) const
    {
        auto bytes = ReadAllBytes(path);
        if (!bytes)
            return bytes.GetError();

        const Bytes& data = bytes.Value();
        std::size_t offset = 0;
        if (data.size() >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF)
            offset = 3; // UTF-8 BOM

        return std::string(reinterpret_cast<const char*>(data.data()) + offset, data.size() - offset);
    }

    Status Vfs::WriteAllBytes(const VirtualPath& path, const void* data, std::size_t size)
    {
        auto resolved = ResolveForWrite(path);
        if (!resolved)
            return resolved.GetError();
        if (resolved.Value().relativePath.empty())
            return MakeError(ErrorCode::IsADirectory, "cannot write to a mount root");
        return Soul::WriteAllBytes(*resolved.Value().backend, resolved.Value().relativePath, data, size, /*atomic*/ true);
    }

    Status Vfs::WriteAllBytes(const VirtualPath& path, const Bytes& data)
    {
        return WriteAllBytes(path, data.data(), data.size());
    }

    Status Vfs::WriteAllText(const VirtualPath& path, std::string_view text)
    {
        return WriteAllBytes(path, text.data(), text.size());
    }


    Status Vfs::CreateDirectories(const VirtualPath& path)
    {
        auto resolved = ResolveForWrite(path);
        if (!resolved)
            return resolved.GetError();
        return resolved.Value().backend->CreateDirectories(resolved.Value().relativePath);
    }

    Status Vfs::Delete(const VirtualPath& path, bool recursive)
    {
        auto resolved = ResolveForWrite(path);
        if (!resolved)
            return resolved.GetError();
        if (resolved.Value().relativePath.empty())
            return MakeError(ErrorCode::InvalidArgument, "a mount root cannot be deleted");
        return resolved.Value().backend->Remove(resolved.Value().relativePath, recursive);
    }

    Status Vfs::Copy(const VirtualPath& source, const VirtualPath& destination, bool overwrite)
    {
        auto from = Resolve(source);
        if (!from)
            return from.GetError();
        auto to = ResolveForWrite(destination);
        if (!to)
            return to.GetError();

        const ResolvedPath& src = from.Value();
        const ResolvedPath& dst = to.Value();
        if (src.relativePath.empty() || dst.relativePath.empty())
            return MakeError(ErrorCode::InvalidArgument, "cannot copy a mount root");
        if (src.backend == dst.backend && src.relativePath == dst.relativePath)
            return MakeError(ErrorCode::InvalidArgument, "source and destination are the same file");

        auto sourceInfo = src.backend->Stat(src.relativePath);
        if (!sourceInfo)
            return sourceInfo.GetError();
        if (sourceInfo.Value().isDirectory)
            return MakeError(ErrorCode::IsADirectory, "Copy supports files only ('" + source.ToString() + "' is a directory)");

        auto destinationInfo = dst.backend->Stat(dst.relativePath);
        if (destinationInfo)
        {
            if (destinationInfo.Value().isDirectory)
                return MakeError(ErrorCode::IsADirectory, "'" + destination.ToString() + "' is a directory");
            if (!overwrite)
                return MakeError(ErrorCode::AlreadyExists, "'" + destination.ToString() + "' already exists");
        }
        else if (destinationInfo.GetError().code != ErrorCode::NotFound)
        {
            return destinationInfo.GetError();
        }

        auto input = src.backend->Open(src.relativePath, FileMode::Read);
        if (!input)
            return input.GetError();

        const std::string temp = dst.relativePath + std::string(kTempSuffix);
        Status status;
        {
            auto output = dst.backend->Open(temp, FileMode::Write);
            if (!output)
                return output.GetError();

            Bytes buffer(64 * 1024);
            for (;;)
            {
                auto read = input.Value()->Read(buffer.data(), buffer.size());
                if (!read) { status = read.GetError(); break; }
                if (read.Value() == 0) break;

                status = output.Value()->WriteAll(buffer.data(), read.Value());
                if (!status) break;
            }
            if (status)
                status = output.Value()->Flush();
        } 

        if (!status)
        {
            (void)dst.backend->Remove(temp, false);
            return status;
        }

        Status renamed = dst.backend->Rename(temp, dst.relativePath, /*overwrite*/ true);
        if (!renamed)
            (void)dst.backend->Remove(temp, false);
        return renamed;
    }

    Status Vfs::Move(const VirtualPath& source, const VirtualPath& destination, bool overwrite)
    {
        auto from = ResolveForWrite(source);
        if (!from)
            return from.GetError();
        auto to = ResolveForWrite(destination);
        if (!to)
            return to.GetError();

        const ResolvedPath& src = from.Value();
        const ResolvedPath& dst = to.Value();
        if (src.relativePath.empty() || dst.relativePath.empty())
            return MakeError(ErrorCode::InvalidArgument, "cannot move a mount root");

        if (src.backend == dst.backend)
            return src.backend->Rename(src.relativePath, dst.relativePath, overwrite);

        Status copied = Copy(source, destination, overwrite);
        if (!copied)
            return copied;
        return src.backend->Remove(src.relativePath, false);
    }

    Status Vfs::Rename(const VirtualPath& path, std::string_view newName)
    {
        if (!path.IsValid())
            return MakeError(ErrorCode::InvalidPath, path.GetError());
        if (path.IsMountRoot())
            return MakeError(ErrorCode::InvalidArgument, "a mount root cannot be renamed");
        if (newName.empty() || newName.find('/') != std::string_view::npos || newName.find('\\') != std::string_view::npos)
            return MakeError(ErrorCode::InvalidArgument, "new name must be a single file name");

        const VirtualPath destination = path.GetParent() / newName;
        if (!destination.IsValid() || destination.GetFileName() != newName || destination.GetParent() != path.GetParent())
            return MakeError(ErrorCode::InvalidPath, "'" + std::string(newName) + "' is not a valid file name");

        return Move(path, destination, /*overwrite*/ false);
    }

    Result<std::vector<DirectoryEntry>> Vfs::Enumerate(const VirtualPath& directory, bool recursive) const
    {
        auto resolved = Resolve(directory);
        if (!resolved)
            return resolved.GetError();

        auto entries = resolved.Value().backend->Enumerate(resolved.Value().relativePath, recursive);
        if (!entries)
            return entries.GetError();

        std::vector<DirectoryEntry> result;
        result.reserve(entries.Value().size());
        for (const BackendEntry& entry : entries.Value())
        {
            if (EndsWith(entry.path, kTempSuffix))
                continue; 

            auto path = VirtualPath::Make(resolved.Value().mount, entry.path);
            if (!path)
                continue; 

            DirectoryEntry item;
            item.path = std::move(path.Value());
            item.isDirectory = entry.isDirectory;
            item.size = entry.size;
            result.push_back(std::move(item));
        }
        std::sort(result.begin(), result.end(),
            [](const DirectoryEntry& a, const DirectoryEntry& b) { return a.path < b.path; });
        return result;
    }

    Result<Scope<FileWatch>> Vfs::Watch(const VirtualPath& path, FileChangeCallback callback)
    {
        if (!callback)
            return MakeError(ErrorCode::InvalidArgument, "file watch callback is empty");

        auto resolved = Resolve(path);
        if (!resolved)
            return resolved.GetError();

        std::string mount = resolved.Value().mount;
        BackendFileChangeCallback translate = [mount, callback = std::move(callback)](const BackendFileChange& change)
            {
                FileChangeEvent event;
                event.type = change.type;
                if (auto p = VirtualPath::Make(mount, change.path)) event.path = std::move(p.Value());
                if (!change.oldPath.empty())
                    if (auto p = VirtualPath::Make(mount, change.oldPath)) event.oldPath = std::move(p.Value());
                callback(event);
            };

        return resolved.Value().backend->Watch(resolved.Value().relativePath, std::move(translate));
    }
}
