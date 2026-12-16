#include <Soulpch.h>
#include <Soul/Project/ProjectDescriptor.h>
#include <Soul/VFS/VirtualPath.h>
#include <nlohmann/json.hpp>


namespace Soul
{
    namespace
    {
        Status ValidateDirectory(std::string_view label, const std::string& directory)
        {
            if (directory.empty())
                return MakeError(ErrorCode::InvalidProject, std::string(label) + " directory is empty");
            // Reuse the VirtualPath rules: no '..', no drive letters, no absolute paths.
            if (directory.front() == '/' || directory.front() == '\\')
                return MakeError(ErrorCode::InvalidProject, std::string(label) + " directory must be relative");
            auto path = VirtualPath::Make("project", directory);
            if (!path || path.Value().IsMountRoot())
                return MakeError(ErrorCode::InvalidProject, "invalid " + std::string(label) + " directory '" + directory + "'");
            return {};
        }

        // Upgrades 'root' in place from 'fromVersion' to kProjectFormatVersion.
        // Version 1 is the first format, so there is nothing to migrate yet. When version 2 exists, add:
        //   if (fromVersion < 2) { /* rewrite fields of version 1 into version 2 */ }
        Status Migrate(nlohmann::json& root, int fromVersion)
        {
            (void)root;
            (void)fromVersion;
            return {};
        }
    }

    Status ProjectDescriptor::Validate() const
    {
        if (formatVersion < 1)
            return MakeError(ErrorCode::InvalidProject, "invalid formatVersion");
        if (name.empty())
            return MakeError(ErrorCode::InvalidProject, "project name is empty");
        if (UUID.IsNull())
            return MakeError(ErrorCode::InvalidProject, "project UUID is missing");

        const std::vector<std::pair<std::string_view, const std::string*>> dirs = {
            { "assets", &directories.assets }, { "source", &directories.source }, { "config", &directories.config },
            { "cache", &directories.cache },   { "build", &directories.build }
        };
        for (std::size_t i = 0; i < dirs.size(); ++i)
        {
            if (Status s = ValidateDirectory(dirs[i].first, *dirs[i].second); !s)
                return s;
            for (std::size_t j = i + 1; j < dirs.size(); ++j)
            {
                if (*dirs[i].second == *dirs[j].second)
                    return MakeError(ErrorCode::InvalidProject,
                        "directories '" + std::string(dirs[i].first) + "' and '" + std::string(dirs[j].first) + "' must differ");
            }
        }

        if (!startupScene.empty())
        {
            auto scene = VirtualPath::Parse(startupScene);
            if (!scene || scene.Value().GetMount() != "project" || scene.Value().IsMountRoot())
                return MakeError(ErrorCode::InvalidProject, "startupScene must be a project:// path");
        }
        return {};
    }

    Result<ProjectDescriptor> ProjectDescriptor::Parse(std::string_view text)
    {
        using nlohmann::json;
        json root = json::parse(text.begin(), text.end(), nullptr, /*allow_exceptions*/ false);
        if (root.is_discarded() || !root.is_object())
            return MakeError(ErrorCode::ParseError, "project descriptor is not a valid JSON object");

        const auto versionField = root.find("formatVersion");
        if (versionField == root.end() || !versionField->is_number_integer())
            return MakeError(ErrorCode::InvalidProject, "project descriptor has no formatVersion");
        const int version = versionField->get<int>();
        if (version < 1)
            return MakeError(ErrorCode::InvalidProject, "project descriptor has an invalid formatVersion");
        if (version > kProjectFormatVersion)
            return MakeError(ErrorCode::UnsupportedVersion,
                "project was saved with format version " + std::to_string(version) +
                ", this engine supports up to " + std::to_string(kProjectFormatVersion));

        if (Status migrated = Migrate(root, version); !migrated)
            return migrated.GetError();

        ProjectDescriptor descriptor;
        try
        {
            descriptor.formatVersion = kProjectFormatVersion;
            descriptor.name = root.value("name", std::string());
            descriptor.version = root.value("version", descriptor.version);
            descriptor.engineVersion = root.value("engineVersion", descriptor.engineVersion);
            descriptor.startupScene = root.value("startupScene", std::string());

            const std::string UUIDText = root.value("UUID", std::string());
            auto UUID = UUID::Parse(UUIDText);
            if (!UUID)
                return MakeError(ErrorCode::InvalidProject, "project descriptor has an invalid UUID");
            descriptor.UUID = *UUID;

            if (const auto dirs = root.find("directories"); dirs != root.end())
            {
                if (!dirs->is_object())
                    return MakeError(ErrorCode::InvalidProject, "'directories' must be an object");
                descriptor.directories.assets = dirs->value("assets", descriptor.directories.assets);
                descriptor.directories.source = dirs->value("source", descriptor.directories.source);
                descriptor.directories.config = dirs->value("config", descriptor.directories.config);
                descriptor.directories.cache = dirs->value("cache", descriptor.directories.cache);
                descriptor.directories.build = dirs->value("build", descriptor.directories.build);
            }
        }
        catch (const nlohmann::json::exception& e) // a field has the wrong type
        {
            return MakeError(ErrorCode::ParseError, std::string("project descriptor has an invalid field: ") + e.what());
        }

        if (Status valid = descriptor.Validate(); !valid)
            return valid.GetError();
        return descriptor;
    }

    std::string ProjectDescriptor::Serialize() const
    {
        nlohmann::json root;
        root["formatVersion"] = formatVersion;
        root["name"] = name;
        root["version"] = version;
        root["UUID"] = UUID.ToString();
        root["engineVersion"] = engineVersion;
        root["directories"] = {
            { "assets", directories.assets },
            { "source", directories.source },
            { "config", directories.config },
            { "cache", directories.cache },
            { "build", directories.build }
        };
        root["startupScene"] = startupScene;
        return root.dump(4) + "\n";
    }
}
