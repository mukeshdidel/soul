#include <Soulpch.h>
#include <Soul/Project/RecentProjects.h>
#include <nlohmann/json.hpp>

namespace Soul
{
    namespace
    {
        constexpr int kRecentProjectsFormatVersion = 1;
    }

    RecentProjects::RecentProjects(Vfs& vfs, VirtualPath file, std::size_t maxEntries)
        : m_Vfs(vfs), m_File(std::move(file)), m_MaxEntries(maxEntries)
    {
    }

    Status RecentProjects::Load()
    {
        m_Entries.clear();

        if (!m_Vfs.Exists(m_File))
        {
            // Distinguish "no file yet" from "user:// is not mounted".
            auto resolved = m_Vfs.Resolve(m_File);
            if (!resolved)
                return resolved.GetError();
            m_Loaded = true;
            return {};
        }

        auto text = m_Vfs.ReadAllText(m_File);
        if (!text)
            return text.GetError();

        using nlohmann::json;
        const json root = json::parse(text.Value(), nullptr, /*allow_exceptions*/ false);
        if (root.is_discarded() || !root.is_object() || !root.contains("projects") || !root["projects"].is_array())
            return MakeError(ErrorCode::ParseError, "recent projects file '" + m_File.ToString() + "' is malformed");

        try
        {
            for (const json& item : root["projects"])
            {
                RecentProject entry;
                entry.descriptorPath = item.value("path", std::string());
                entry.name = item.value("name", std::string());
                entry.UUID = item.value("UUID", std::string());
                entry.lastOpened = item.value("lastOpened", std::int64_t(0));
                if (!entry.descriptorPath.empty())
                    m_Entries.push_back(std::move(entry));
            }
        }
        catch (const nlohmann::json::exception& e)
        {
            m_Entries.clear();
            return MakeError(ErrorCode::ParseError, std::string("recent projects file has an invalid field: ") + e.what());
        }

        if (m_Entries.size() > m_MaxEntries)
            m_Entries.resize(m_MaxEntries);
        m_Loaded = true;
        return {};
    }

    Status RecentProjects::Save() const
    {
        nlohmann::json root;
        root["formatVersion"] = kRecentProjectsFormatVersion;
        root["projects"] = nlohmann::json::array();
        for (const RecentProject& entry : m_Entries)
        {
            root["projects"].push_back({
                { "path", entry.descriptorPath },
                { "name", entry.name },
                { "UUID", entry.UUID },
                { "lastOpened", entry.lastOpened }
                });
        }

        // Make sure the folder exists (first run on a fresh user profile).
        if (Status dir = m_Vfs.CreateDirectories(m_File.GetParent()); !dir)
            return dir;
        return m_Vfs.WriteAllText(m_File, root.dump(4) + "\n");
    }

    void RecentProjects::Add(const std::string& descriptorPath, const std::string& name, const std::string& UUID)
    {
        Remove(descriptorPath);

        RecentProject entry;
        entry.descriptorPath = descriptorPath;
        entry.name = name;
        entry.UUID = UUID;
        entry.lastOpened = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        m_Entries.insert(m_Entries.begin(), std::move(entry));
        if (m_Entries.size() > m_MaxEntries)
            m_Entries.resize(m_MaxEntries);
    }

    bool RecentProjects::Remove(const std::string& descriptorPath)
    {
        const auto it = std::remove_if(m_Entries.begin(), m_Entries.end(),
            [&](const RecentProject& e) { return e.descriptorPath == descriptorPath; });
        const bool removed = it != m_Entries.end();
        m_Entries.erase(it, m_Entries.end());
        return removed;
    }

    void RecentProjects::Clear()
    {
        m_Entries.clear();
    }
}
