#pragma once
#include <Soulpch.h>
#include <Soul/Core/Result.h>
#include <Soul/VFS/Vfs.h>
#include <Soul/VFS/VirtualPath.h>


namespace Soul
{
    struct RecentProject
    {
        std::string descriptorPath; // absolute, UTF-8, '/'-separated.
        std::string name;
        std::string UUID;
        std::int64_t lastOpened = 0; 
    };

  
    class RecentProjects
    {
    public:
        explicit RecentProjects(Vfs& vfs, VirtualPath file = VirtualPath("user://RecentProjects.json"), std::size_t maxEntries = 10);

        Status Load();  
        Status Save() const;

        void Add(const std::string& descriptorPath, const std::string& name, const std::string& UUID); // moves to front
        bool Remove(const std::string& descriptorPath);
        void Clear();

        bool IsLoaded() const { return m_Loaded; }
        const std::vector<RecentProject>& GetEntries() const { return m_Entries; } 

    private:
        Vfs& m_Vfs;
        VirtualPath m_File;
        std::size_t m_MaxEntries;
        std::vector<RecentProject> m_Entries;
        bool m_Loaded = false;
    };
}
