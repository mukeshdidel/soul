#pragma once
#include <Soulpch.h>
#include <Soul/Core/Result.h>
#include <Soul/VFS/FileWatch.h>
#include <Soul/VFS/StorageBackend.h>
#include <Soul/VFS/VirtualPath.h>



namespace Soul
{

    namespace MountNames
    {
        inline constexpr std::string_view Engine = "engine";
        inline constexpr std::string_view Editor = "editor";
        inline constexpr std::string_view User = "user";
        inline constexpr std::string_view Project = "project";
        inline constexpr std::string_view Cache = "cache";
    }

    struct MountOptions
    {
        bool readOnly = false; 
    };

    struct MountInfo
    {
        std::string name;
        std::string backendName;
        bool readOnly = false;
        std::uint64_t generation = 0;
        std::optional<std::filesystem::path> physicalRoot; 
    };

    struct ResolvedPath
    {
        std::string mount;
        std::string relativePath;
        Ref<StorageBackend> backend;
        bool readOnly = false;
        std::uint64_t generation = 0;
    };

    struct DirectoryEntry
    {
        VirtualPath path;
        bool isDirectory = false;
        std::uint64_t size = 0;
    };


    class Vfs
    {
    public:
        Vfs() = default;
        Vfs(const Vfs&) = delete;
        Vfs& operator=(const Vfs&) = delete;

      
        Status Mount(std::string_view name, Ref<StorageBackend> backend, MountOptions options = {});
        Status Replace(std::string_view name, Ref<StorageBackend> backend, MountOptions options = {});
        Status MountDirectory(std::string_view name, const std::filesystem::path& directory, MountOptions options = {});
        Status ReplaceDirectory(std::string_view name, const std::filesystem::path& directory, MountOptions options = {});
        Status Unmount(std::string_view name);

        bool IsMounted(std::string_view name) const;
        std::optional<MountInfo> GetMountInfo(std::string_view name) const;
        std::vector<MountInfo> GetMounts() const; // sorted by name

        Result<ResolvedPath> Resolve(const VirtualPath& path) const;
        Result<std::filesystem::path> GetPhysicalPath(const VirtualPath& path) const;

        bool Exists(const VirtualPath& path) const;
        bool IsFile(const VirtualPath& path) const;
        bool IsDirectory(const VirtualPath& path) const;
        Result<FileInfo> Stat(const VirtualPath& path) const;
        Result<std::uint64_t> FileSize(const VirtualPath& path) const;
        Result<std::chrono::system_clock::time_point> ModificationTime(const VirtualPath& path) const;

        Result<Scope<FileStream>> Open(const VirtualPath& path, FileMode mode);

        Result<Bytes> ReadAllBytes(const VirtualPath& path) const;
        Result<std::string> ReadAllText(const VirtualPath& path) const; // strips a UTF-8 BOM
        Status WriteAllBytes(const VirtualPath& path, const void* data, std::size_t size);
        Status WriteAllBytes(const VirtualPath& path, const Bytes& data);
        Status WriteAllText(const VirtualPath& path, std::string_view text);

        Status CreateDirectories(const VirtualPath& path);
        Status Delete(const VirtualPath& path, bool recursive = false);
        Status Copy(const VirtualPath& source, const VirtualPath& destination, bool overwrite = false);
        Status Move(const VirtualPath& source, const VirtualPath& destination, bool overwrite = false);
        Status Rename(const VirtualPath& path, std::string_view newName);

        Result<std::vector<DirectoryEntry>> Enumerate(const VirtualPath& directory, bool recursive = false) const;

        Result<Scope<FileWatch>> Watch(const VirtualPath& path, FileChangeCallback callback);

    private:
        struct MountEntry
        {
            Ref<StorageBackend> backend;
            bool readOnly = false;
            std::uint64_t generation = 0;
        };

        Status Install(std::string_view name, Ref<StorageBackend> backend, MountOptions options, bool replace);
        Result<ResolvedPath> ResolveForWrite(const VirtualPath& path) const;

        mutable std::shared_mutex m_Mutex;
        std::unordered_map<std::string, MountEntry> m_Mounts;
        std::atomic<std::uint64_t> m_NextGeneration{ 1 };
    };
}
