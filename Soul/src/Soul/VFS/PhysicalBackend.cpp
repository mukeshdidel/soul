#include <Soulpch.h>
#include <Soul/VFS/PhysicalBackend.h>
#include <Soul/Core/Platform.h>

namespace fs = std::filesystem;

namespace Soul
{
    namespace
    {
        ErrorCode MapCode(const std::error_code& ec)
        {
            if (ec == std::errc::no_such_file_or_directory) return ErrorCode::NotFound;
            if (ec == std::errc::permission_denied || ec == std::errc::operation_not_permitted) return ErrorCode::AccessDenied;
            if (ec == std::errc::file_exists) return ErrorCode::AlreadyExists;
            if (ec == std::errc::not_a_directory) return ErrorCode::NotADirectory;
            if (ec == std::errc::is_a_directory) return ErrorCode::IsADirectory;
            return ErrorCode::IoError;
        }

        Error FsError(const std::error_code& ec, std::string_view action, std::string_view path)
        {
            return MakeError(MapCode(ec), std::string(action) + " '" + std::string(path) + "' failed: " + ec.message());
        }

        std::chrono::system_clock::time_point ToSystemTime(fs::file_time_type time)
        {
            return std::chrono::clock_cast<std::chrono::system_clock>(time);
        }

        class PhysicalFileStream final : public FileStream
        {
        public:
            PhysicalFileStream(std::fstream file, FileMode mode, std::string name)
                : m_File(std::move(file)), m_Mode(mode), m_Name(std::move(name)) {
            }

            Result<std::size_t> Read(void* destination, std::size_t bytes) override
            {
                if (m_Mode == FileMode::Write || m_Mode == FileMode::Append)
                    return MakeError(ErrorCode::InvalidArgument, "stream '" + m_Name + "' was not opened for reading");
                if (bytes == 0)
                    return std::size_t(0);

                SwitchTo(Op::Read);
                m_File.read(static_cast<char*>(destination), static_cast<std::streamsize>(bytes));
                const std::size_t count = static_cast<std::size_t>(m_File.gcount());

                if (m_File.eof())
                {
                    m_File.clear(); 
                }
                else if (m_File.fail())
                {
                    m_File.clear();
                    return MakeError(ErrorCode::IoError, "read from '" + m_Name + "' failed");
                }
                return count;
            }

            Result<std::size_t> Write(const void* source, std::size_t bytes) override
            {
                if (m_Mode == FileMode::Read)
                    return MakeError(ErrorCode::ReadOnly, "stream '" + m_Name + "' was not opened for writing");
                if (bytes == 0)
                    return std::size_t(0);

                SwitchTo(Op::Write);
                m_File.write(static_cast<const char*>(source), static_cast<std::streamsize>(bytes));
                if (!m_File)
                {
                    m_File.clear();
                    return MakeError(ErrorCode::IoError, "write to '" + m_Name + "' failed");
                }
                return bytes;
            }

            Status Seek(std::int64_t offset, SeekOrigin origin) override
            {
                std::ios_base::seekdir dir = std::ios_base::beg;
                if (origin == SeekOrigin::Current) dir = std::ios_base::cur;
                else if (origin == SeekOrigin::End) dir = std::ios_base::end;

                m_File.clear();
                m_File.seekg(static_cast<std::streamoff>(offset), dir);
                if (!m_File)
                {
                    m_File.clear();
                    return MakeError(ErrorCode::IoError, "seek in '" + m_Name + "' failed");
                }
                m_LastOp = Op::None;
                return {};
            }

            Result<std::uint64_t> Tell() override
            {
                const std::streampos position = m_File.tellg();
                if (position == std::streampos(-1))
                {
                    m_File.clear();
                    return MakeError(ErrorCode::IoError, "tell in '" + m_Name + "' failed");
                }
                return static_cast<std::uint64_t>(static_cast<std::streamoff>(position));
            }

            Result<std::uint64_t> Size() override
            {
                auto position = Tell();
                if (!position)
                    return position.GetError();

                m_File.seekg(0, std::ios_base::end);
                const std::streampos end = m_File.tellg();
                m_File.clear();
                m_File.seekg(static_cast<std::streamoff>(position.Value()), std::ios_base::beg);
                if (end == std::streampos(-1) || !m_File)
                {
                    m_File.clear();
                    return MakeError(ErrorCode::IoError, "size query of '" + m_Name + "' failed");
                }
                m_LastOp = Op::None;
                return static_cast<std::uint64_t>(static_cast<std::streamoff>(end));
            }

            Status Flush() override
            {
                m_File.flush();
                if (!m_File)
                {
                    m_File.clear();
                    return MakeError(ErrorCode::IoError, "flush of '" + m_Name + "' failed");
                }
                return {};
            }

            FileMode Mode() const override { return m_Mode; }

        private:
            enum class Op { None, Read, Write };

            // C++ requires a positioning call between switching from reading to writing on one stream.
            void SwitchTo(Op op)
            {
                if (m_LastOp != Op::None && m_LastOp != op)
                    m_File.seekg(m_File.tellg());
                m_LastOp = op;
            }

            std::fstream m_File;
            FileMode m_Mode;
            std::string m_Name;
            Op m_LastOp = Op::None;
        };
    }

    Result<Ref<PhysicalBackend>> PhysicalBackend::Create(const fs::path& root, bool createIfMissing)
    {
        if (root.empty())
            return MakeError(ErrorCode::InvalidArgument, "physical backend root is empty");

        std::error_code ec;
        const fs::path absolute = fs::absolute(root, ec);
        if (ec)
            return FsError(ec, "resolving", PathToUtf8(root));

        const bool exists = fs::exists(absolute, ec);
        if (!exists)
        {
            if (!createIfMissing)
                return MakeError(ErrorCode::NotFound, "directory '" + PathToUtf8(absolute) + "' does not exist");
            fs::create_directories(absolute, ec);
            if (ec)
                return FsError(ec, "creating directory", PathToUtf8(absolute));
        }
        else if (!fs::is_directory(absolute, ec))
        {
            return MakeError(ErrorCode::NotADirectory, "'" + PathToUtf8(absolute) + "' is not a directory");
        }

        const fs::path canonical = fs::canonical(absolute, ec);
        if (ec)
            return FsError(ec, "canonicalizing", PathToUtf8(absolute));

        Ref<PhysicalBackend> backend(new PhysicalBackend(canonical));
        return backend;
    }

    Result<fs::path> PhysicalBackend::ToPhysical(std::string_view path) const
    {
        if (!path.empty())
        {
            if (path.front() == '/' || path.find('\\') != std::string_view::npos || path.find(':') != std::string_view::npos)
                return MakeError(ErrorCode::InvalidPath, "invalid backend path '" + std::string(path) + "'");

            std::size_t start = 0;
            while (start <= path.size())
            {
                const std::size_t end = path.find('/', start);
                const std::string_view segment = path.substr(start, end == std::string_view::npos ? end : end - start);
                if (segment.empty() || segment == "." || segment == "..")
                    return MakeError(ErrorCode::InvalidPath, "backend path is not normalised '" + std::string(path) + "'");
                if (end == std::string_view::npos)
                    break;
                start = end + 1;
            }
        }

        fs::path full = path.empty() ? m_Root : (m_Root / PathFromUtf8(path));

        // Defence in depth against symlink/junction escapes: the fully resolved location must stay inside the root.
        std::error_code ec;
        const fs::path resolved = fs::weakly_canonical(full, ec);
        if (ec)
            return FsError(ec, "resolving", path);

        const fs::path relative = resolved.lexically_relative(m_Root);
        if (relative.empty() || *relative.begin() == "..")
            return MakeError(ErrorCode::AccessDenied, "path '" + std::string(path) + "' resolves outside of its mount");

        return full;
    }

    std::optional<fs::path> PhysicalBackend::GetPhysicalPath(std::string_view path) const
    {
        auto physical = ToPhysical(path);
        if (!physical)
            return std::nullopt;
        return physical.Value();
    }

    Result<FileInfo> PhysicalBackend::Stat(std::string_view path) const
    {
        auto physical = ToPhysical(path);
        if (!physical)
            return physical.GetError();

        std::error_code ec;
        const fs::file_status status = fs::status(physical.Value(), ec);
        if (status.type() == fs::file_type::not_found)
            return MakeError(ErrorCode::NotFound, "'" + std::string(path) + "' does not exist");
        if (ec)
            return FsError(ec, "stat", path);

        FileInfo info;
        info.isDirectory = status.type() == fs::file_type::directory;
        if (status.type() == fs::file_type::regular)
        {
            info.size = fs::file_size(physical.Value(), ec);
            if (ec)
                return FsError(ec, "reading size of", path);
        }

        const fs::file_time_type time = fs::last_write_time(physical.Value(), ec);
        if (!ec)
            info.modified = ToSystemTime(time);
        return info;
    }

    Result<Scope<FileStream>> PhysicalBackend::Open(std::string_view path, FileMode mode)
    {
        auto physical = ToPhysical(path);
        if (!physical)
            return physical.GetError();
        const fs::path& full = physical.Value();

        std::error_code ec;
        const fs::file_status status = fs::status(full, ec);
        if (status.type() == fs::file_type::directory)
            return MakeError(ErrorCode::IsADirectory, "'" + std::string(path) + "' is a directory");

        std::ios_base::openmode flags = std::ios_base::binary;
        switch (mode)
        {
        case FileMode::Read:
            if (status.type() == fs::file_type::not_found)
                return MakeError(ErrorCode::NotFound, "'" + std::string(path) + "' does not exist");
            flags |= std::ios_base::in;
            break;
        case FileMode::ReadWrite:
            if (status.type() == fs::file_type::not_found)
                return MakeError(ErrorCode::NotFound, "'" + std::string(path) + "' does not exist");
            flags |= std::ios_base::in | std::ios_base::out;
            break;
        case FileMode::Write:
            flags |= std::ios_base::out | std::ios_base::trunc;
            break;
        case FileMode::Append:
            flags |= std::ios_base::out | std::ios_base::app;
            break;
        }

        if (mode == FileMode::Write || mode == FileMode::Append)
        {
            if (path.empty() || !fs::is_directory(full.parent_path(), ec))
                return MakeError(ErrorCode::NotFound, "parent directory of '" + std::string(path) + "' does not exist");
        }

        std::fstream file(full, flags);
        if (!file.is_open())
            return MakeError(ErrorCode::AccessDenied, "could not open '" + std::string(path) + "'");

        Scope<FileStream> stream = std::make_unique<PhysicalFileStream>(std::move(file), mode, std::string(path));
        return stream;
    }

    Status PhysicalBackend::CreateDirectories(std::string_view path)
    {
        auto physical = ToPhysical(path);
        if (!physical)
            return physical.GetError();

        std::error_code ec;
        if (fs::exists(physical.Value(), ec))
        {
            if (fs::is_directory(physical.Value(), ec))
                return {}; // idempotent
            return MakeError(ErrorCode::AlreadyExists, "'" + std::string(path) + "' exists and is not a directory");
        }

        fs::create_directories(physical.Value(), ec);
        if (ec)
            return FsError(ec, "creating directory", path);
        return {};
    }

    Status PhysicalBackend::Remove(std::string_view path, bool recursive)
    {
        if (path.empty())
            return MakeError(ErrorCode::InvalidArgument, "the root of a backend cannot be removed");

        auto physical = ToPhysical(path);
        if (!physical)
            return physical.GetError();

        std::error_code ec;
        const fs::file_status status = fs::symlink_status(physical.Value(), ec);
        if (status.type() == fs::file_type::not_found)
            return MakeError(ErrorCode::NotFound, "'" + std::string(path) + "' does not exist");

        if (status.type() == fs::file_type::directory && recursive)
            fs::remove_all(physical.Value(), ec);
        else
            fs::remove(physical.Value(), ec);

        if (ec)
            return FsError(ec, "removing", path);
        return {};
    }

    Status PhysicalBackend::Rename(std::string_view from, std::string_view to, bool overwrite)
    {
        if (from.empty() || to.empty())
            return MakeError(ErrorCode::InvalidArgument, "cannot rename a backend root");

        auto source = ToPhysical(from);
        if (!source)
            return source.GetError();
        auto destination = ToPhysical(to);
        if (!destination)
            return destination.GetError();

        std::error_code ec;
        const fs::file_status sourceStatus = fs::symlink_status(source.Value(), ec);
        if (sourceStatus.type() == fs::file_type::not_found)
            return MakeError(ErrorCode::NotFound, "'" + std::string(from) + "' does not exist");

        const fs::file_status destinationStatus = fs::symlink_status(destination.Value(), ec);
        if (destinationStatus.type() != fs::file_type::not_found)
        {
            if (!overwrite)
                return MakeError(ErrorCode::AlreadyExists, "'" + std::string(to) + "' already exists");
            if (destinationStatus.type() == fs::file_type::directory || sourceStatus.type() == fs::file_type::directory)
                return MakeError(ErrorCode::AlreadyExists, "refusing to overwrite a directory with '" + std::string(to) + "'");
        }

        fs::rename(source.Value(), destination.Value(), ec);
        if (ec)
            return FsError(ec, "renaming", from);
        return {};
    }

    Result<std::vector<BackendEntry>> PhysicalBackend::Enumerate(std::string_view path, bool recursive) const
    {
        auto physical = ToPhysical(path);
        if (!physical)
            return physical.GetError();

        std::error_code ec;
        const fs::file_status status = fs::status(physical.Value(), ec);
        if (status.type() == fs::file_type::not_found)
            return MakeError(ErrorCode::NotFound, "'" + std::string(path) + "' does not exist");
        if (status.type() != fs::file_type::directory)
            return MakeError(ErrorCode::NotADirectory, "'" + std::string(path) + "' is not a directory");

        std::vector<BackendEntry> entries;
        auto collect = [&](auto iterator) -> Status
            {
                const decltype(iterator) end;
                for (; iterator != end; iterator.increment(ec))
                {
                    if (ec)
                        return FsError(ec, "enumerating", path);

                    BackendEntry entry;
                    entry.path = PathToUtf8(iterator->path().lexically_relative(m_Root));
                    entry.isDirectory = iterator->is_directory(ec);
                    if (!entry.isDirectory)
                    {
                        std::error_code sizeError;
                        const auto size = iterator->file_size(sizeError);
                        entry.size = sizeError ? 0 : static_cast<std::uint64_t>(size);
                    }
                    ec.clear();
                    entries.push_back(std::move(entry));
                }
                if (ec)
                    return FsError(ec, "enumerating", path);
                return {};
            };

        const auto options = fs::directory_options::skip_permission_denied;
        Status result;
        if (recursive)
        {
            fs::recursive_directory_iterator it(physical.Value(), options, ec);
            if (ec) return FsError(ec, "enumerating", path);
            result = collect(std::move(it));
        }
        else
        {
            fs::directory_iterator it(physical.Value(), options, ec);
            if (ec) return FsError(ec, "enumerating", path);
            result = collect(std::move(it));
        }
        if (!result)
            return result.GetError();

        std::sort(entries.begin(), entries.end(),
            [](const BackendEntry& a, const BackendEntry& b) { return a.path < b.path; });
        return entries;
    }
}
