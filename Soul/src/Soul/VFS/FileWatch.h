#pragma once

#include <Soul/VFS/VirtualPath.h>

#include <functional>
#include <string>

namespace Soul
{
    // File-change notification types. Nothing in the engine produces these yet:
    // StorageBackend::Watch() returns NotSupported by default. The types exist now so that
    // the Editor and Asset Pipeline can be written against a stable API.
    enum class FileChangeType { Created, Modified, Deleted, Renamed };

    // Backend-level event: paths are relative to the backend root, '/'-separated.
    struct BackendFileChange
    {
        FileChangeType type = FileChangeType::Modified;
        std::string path;
        std::string oldPath; // only for Renamed
    };

    // Public event: paths are virtual paths.
    struct FileChangeEvent
    {
        FileChangeType type = FileChangeType::Modified;
        VirtualPath path;
        VirtualPath oldPath; // only for Renamed
    };

    using BackendFileChangeCallback = std::function<void(const BackendFileChange&)>;
    using FileChangeCallback = std::function<void(const FileChangeEvent&)>;

    // RAII subscription. Destroying the handle stops the notifications.
    // Callbacks may be invoked on a background thread.
    class FileWatch
    {
    public:
        virtual ~FileWatch() = default;
    };
}
