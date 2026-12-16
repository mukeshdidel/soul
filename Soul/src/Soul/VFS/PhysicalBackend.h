#pragma once

#include <Soul/VFS/StorageBackend.h>
#include <Soulpch.h>

namespace Soul
{
    class PhysicalBackend final : public StorageBackend
    {
    public:
        static Result<Ref<PhysicalBackend>> Create(const std::filesystem::path& root, bool createIfMissing = false);

        std::string_view GetName() const override { return "physical"; }
        const std::filesystem::path& GetRoot() const { return m_Root; }

        Result<FileInfo> Stat(std::string_view path) const override;
        Result<Scope<FileStream>> Open(std::string_view path, FileMode mode) override;
        Status CreateDirectories(std::string_view path) override;
        Status Remove(std::string_view path, bool recursive) override;
        Status Rename(std::string_view from, std::string_view to, bool overwrite) override;
        Result<std::vector<BackendEntry>> Enumerate(std::string_view path, bool recursive) const override;
        std::optional<std::filesystem::path> GetPhysicalPath(std::string_view path) const override;

    private:
        explicit PhysicalBackend(std::filesystem::path canonicalRoot) : m_Root(std::move(canonicalRoot)) {}
        Result<std::filesystem::path> ToPhysical(std::string_view path) const;

        std::filesystem::path m_Root; 
    };
}
