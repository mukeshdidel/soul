#include <Soulpch.h>
#include <Soul/VFS/StorageBackend.h>



namespace Soul
{
    Status FileStream::ReadExact(void* destination, std::size_t bytes)
    {
        auto* out = static_cast<std::uint8_t*>(destination);
        std::size_t total = 0;
        while (total < bytes)
        {
            auto read = Read(out + total, bytes - total);
            if (!read)
                return read.GetError();
            if (read.Value() == 0)
                return MakeError(ErrorCode::IoError, "unexpected end of file");
            total += read.Value();
        }
        return {};
    }

    Status FileStream::WriteAll(const void* source, std::size_t bytes)
    {
        const auto* in = static_cast<const std::uint8_t*>(source);
        std::size_t total = 0;
        while (total < bytes)
        {
            auto written = Write(in + total, bytes - total);
            if (!written)
                return written.GetError();
            if (written.Value() == 0)
                return MakeError(ErrorCode::IoError, "write made no progress");
            total += written.Value();
        }
        return {};
    }

    Result<Bytes> FileStream::ReadToEnd()
    {
        Bytes data;
        constexpr std::size_t kChunk = 64 * 1024;

        // Reserve based on the remaining size when known, to avoid repeated reallocation.
        auto size = Size();
        auto position = Tell();
        if (size && position && size.Value() > position.Value())
            data.reserve(static_cast<std::size_t>(size.Value() - position.Value()));

        for (;;)
        {
            const std::size_t old = data.size();
            data.resize(old + kChunk);
            auto read = Read(data.data() + old, kChunk);
            if (!read)
                return read.GetError();
            data.resize(old + read.Value());
            if (read.Value() == 0)
                break;
        }
        return data;
    }

    Result<Bytes> ReadAllBytes(StorageBackend& backend, std::string_view path)
    {
        auto stream = backend.Open(path, FileMode::Read);
        if (!stream)
            return stream.GetError();
        return stream.Value()->ReadToEnd();
    }

    Status WriteAllBytes(StorageBackend& backend, std::string_view path, const void* data, std::size_t size, bool atomic)
    {
        const std::string target(path);
        const std::string written = atomic ? target + ".soultmp" : target;

        {
            auto stream = backend.Open(written, FileMode::Write);
            if (!stream)
                return stream.GetError();

            Status status = stream.Value()->WriteAll(data, size);
            if (status)
                status = stream.Value()->Flush();
            if (!status)
            {
                stream.Value().reset(); // close before removing
                if (atomic)
                    (void)backend.Remove(written, false);
                return status;
            }
        } // stream closed here

        if (atomic)
        {
            Status renamed = backend.Rename(written, target, /*overwrite*/ true);
            if (!renamed)
            {
                (void)backend.Remove(written, false);
                return renamed;
            }
        }
        return {};
    }
}
