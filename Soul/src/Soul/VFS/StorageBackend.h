#pragma once
#include <Soulpch.h>
#include <Soul/Core/Result.h>
#include <Soul/VFS/FileWatch.h>


namespace Soul
{
    using Bytes = std::vector<std::uint8_t>;

    enum class FileMode
    {
        Read,       
        Write,      
        Append,     
        ReadWrite  
    };

    enum class SeekOrigin { Begin, Current, End };

    class FileStream
    {
    public:
        virtual ~FileStream() = default;

        virtual Result<std::size_t> Read(void* destination, std::size_t bytes) = 0;
        virtual Result<std::size_t> Write(const void* source, std::size_t bytes) = 0;
        virtual Status Seek(std::int64_t offset, SeekOrigin origin) = 0;
        virtual Result<std::uint64_t> Tell() = 0;
        virtual Result<std::uint64_t> Size() = 0;
        virtual Status Flush() = 0;
        virtual FileMode Mode() const = 0;

        Status ReadExact(void* destination, std::size_t bytes);
        Status WriteAll(const void* source, std::size_t bytes);
        Result<Bytes> ReadToEnd();
    };

    struct FileInfo
    {
        bool isDirectory = false;
        std::uint64_t size = 0; 
        std::chrono::system_clock::time_point modified{};
    };

    struct BackendEntry
    {
        std::string path; 
        bool isDirectory = false;
        std::uint64_t size = 0;
    };

    class StorageBackend
    {
    public:
        virtual ~StorageBackend() = default;

        virtual std::string_view GetName() const = 0; 

        virtual Result<FileInfo> Stat(std::string_view path) const = 0; 
        virtual Result<Scope<FileStream>> Open(std::string_view path, FileMode mode) = 0;
        virtual Status CreateDirectories(std::string_view path) = 0;
        virtual Status Remove(std::string_view path, bool recursive) = 0;
        virtual Status Rename(std::string_view from, std::string_view to, bool overwrite) = 0;
        virtual Result<std::vector<BackendEntry>> Enumerate(std::string_view path, bool recursive) const = 0;

        virtual std::optional<std::filesystem::path> GetPhysicalPath(std::string_view path) const
        {
            (void)path;
            return std::nullopt;
        }

        virtual Result<Scope<FileWatch>> Watch(std::string_view path, BackendFileChangeCallback callback)
        {
            (void)path;
            (void)callback;
            return MakeError(ErrorCode::NotSupported, "this storage backend does not support file watching");
        }
    };

    Result<Bytes> ReadAllBytes(StorageBackend& backend, std::string_view path);
    Status WriteAllBytes(StorageBackend& backend, std::string_view path, const void* data, std::size_t size, bool atomic);
}
