#include <Soulpch.h>
#include <Soul/VFS/VirtualPath.h>


namespace Soul
{
    namespace
    {
        constexpr std::size_t kMaxMountNameLength = 32;
        constexpr std::size_t kMaxSegmentLength = 255;
        constexpr std::size_t kMaxPathLength = 1024;

        bool IsReservedDeviceName(std::string_view segment)
        {
            // Windows device names are reserved regardless of extension ("con.txt" is still CON).
            const std::size_t dot = segment.find('.');
            std::string stem(segment.substr(0, dot));
            std::transform(stem.begin(), stem.end(), stem.begin(),
                [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

            if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL")
                return true;
            if (stem.size() == 4 && (stem.rfind("COM", 0) == 0 || stem.rfind("LPT", 0) == 0) &&
                std::isdigit(static_cast<unsigned char>(stem[3])))
                return true;
            return false;
        }

        // Returns an empty string if the segment is acceptable, else the reason.
        std::string ValidateSegment(std::string_view segment)
        {
            if (segment.size() > kMaxSegmentLength)
                return "path segment is too long";

            for (const char c : segment)
            {
                const unsigned char u = static_cast<unsigned char>(c);
                if (u < 0x20 || u == 0x7F)
                    return "path contains a control character";
                switch (c)
                {
                case ':': case '*': case '?': case '"': case '<': case '>': case '|':
                    return std::string("path contains the forbidden character '") + c + "'";
                default: break;
                }
            }

            if (segment.back() == '.' || segment.back() == ' ')
                return "path segment may not end with '.' or a space";
            if (IsReservedDeviceName(segment))
                return "path segment is a reserved device name";
            return {};
        }

        // Normalises 'relative' into a '/'-joined string. On failure returns the reason.
        // 'segments' is seeded with the existing segments (for Join).
        std::string NormalizeInto(std::string_view relative, std::vector<std::string>& segments)
        {
            std::string current;
            auto flush = [&]() -> std::string
                {
                    if (current.empty() || current == ".")
                    {
                        current.clear();
                        return {};
                    }
                    if (current == "..")
                    {
                        if (segments.empty())
                            return "path escapes its mount root ('..' above the root)";
                        segments.pop_back();
                        current.clear();
                        return {};
                    }
                    if (std::string reason = ValidateSegment(current); !reason.empty())
                        return reason;
                    segments.push_back(std::move(current));
                    current.clear();
                    return {};
                };

            for (const char c : relative)
            {
                if (c == '/' || c == '\\')
                {
                    if (std::string reason = flush(); !reason.empty())
                        return reason;
                }
                else
                {
                    current.push_back(c);
                }
            }
            return flush();
        }

        std::string JoinSegments(const std::vector<std::string>& segments)
        {
            std::string out;
            for (std::size_t i = 0; i < segments.size(); ++i)
            {
                if (i != 0) out.push_back('/');
                out += segments[i];
            }
            return out;
        }

        std::vector<std::string> SplitSegments(const std::string& normalized)
        {
            std::vector<std::string> out;
            std::size_t start = 0;
            while (start < normalized.size())
            {
                const std::size_t end = normalized.find('/', start);
                out.push_back(normalized.substr(start, end == std::string::npos ? end : end - start));
                if (end == std::string::npos) break;
                start = end + 1;
            }
            return out;
        }
    }

    bool VirtualPath::IsValidMountName(std::string_view name)
    {
        if (name.empty() || name.size() > kMaxMountNameLength)
            return false;
        if (!std::isalpha(static_cast<unsigned char>(name[0])))
            return false;
        return std::all_of(name.begin(), name.end(), [](unsigned char c)
            { return std::isalnum(c) || c == '_' || c == '-'; });
    }

    std::string VirtualPath::NormalizeMountName(std::string_view name)
    {
        std::string out(name);
        std::transform(out.begin(), out.end(), out.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return out;
    }

    Result<VirtualPath> VirtualPath::Parse(std::string_view text)
    {
        if (text.size() > kMaxPathLength)
            return MakeError(ErrorCode::InvalidPath, "virtual path is too long");

        const std::size_t separator = text.find("://");
        if (separator == std::string_view::npos)
            return MakeError(ErrorCode::InvalidPath, "virtual path has no mount ('" + std::string(text) + "')");

        const std::string_view mount = text.substr(0, separator);
        if (!IsValidMountName(mount))
            return MakeError(ErrorCode::InvalidPath, "invalid mount name '" + std::string(mount) + "'");

        return Make(mount, text.substr(separator + 3));
    }

    Result<VirtualPath> VirtualPath::Make(std::string_view mount, std::string_view relativePath)
    {
        if (!IsValidMountName(mount))
            return MakeError(ErrorCode::InvalidPath, "invalid mount name '" + std::string(mount) + "'");
        if (relativePath.size() > kMaxPathLength)
            return MakeError(ErrorCode::InvalidPath, "virtual path is too long");

        std::vector<std::string> segments;
        if (std::string reason = NormalizeInto(relativePath, segments); !reason.empty())
            return MakeError(ErrorCode::InvalidPath, reason + " ('" + std::string(relativePath) + "')");

        VirtualPath path;
        path.m_Mount = NormalizeMountName(mount);
        path.m_Relative = JoinSegments(segments);
        return path;
    }

    VirtualPath::VirtualPath(std::string_view text)
    {
        auto parsed = Parse(text);
        if (parsed)
            *this = std::move(parsed.Value());
        else
            m_Error = parsed.GetError().message;
    }

    std::string VirtualPath::ToString() const
    {
        if (!IsValid())
            return {};
        return m_Mount + "://" + m_Relative;
    }

    std::string VirtualPath::GetFileName() const
    {
        const std::size_t slash = m_Relative.rfind('/');
        return slash == std::string::npos ? m_Relative : m_Relative.substr(slash + 1);
    }

    std::string VirtualPath::GetExtension() const
    {
        const std::string name = GetFileName();
        const std::size_t dot = name.rfind('.');
        if (dot == std::string::npos || dot == 0)
            return {};
        return name.substr(dot);
    }

    std::string VirtualPath::GetStem() const
    {
        const std::string name = GetFileName();
        const std::string ext = GetExtension();
        return name.substr(0, name.size() - ext.size());
    }

    VirtualPath VirtualPath::GetParent() const
    {
        VirtualPath parent = *this;
        if (!IsValid() || m_Relative.empty())
            return parent;
        const std::size_t slash = m_Relative.rfind('/');
        parent.m_Relative = slash == std::string::npos ? std::string() : m_Relative.substr(0, slash);
        return parent;
    }

    Result<VirtualPath> VirtualPath::Join(std::string_view relative) const
    {
        if (!IsValid())
            return MakeError(ErrorCode::InvalidPath, "cannot join onto an invalid virtual path");
        if (relative.find("://") != std::string_view::npos)
            return MakeError(ErrorCode::InvalidPath, "joined path must be relative, not contain a mount");
        if (!relative.empty() && (relative.front() == '/' || relative.front() == '\\'))
            return MakeError(ErrorCode::InvalidPath, "joined path must be relative, not absolute");

        std::vector<std::string> segments = SplitSegments(m_Relative);
        if (std::string reason = NormalizeInto(relative, segments); !reason.empty())
            return MakeError(ErrorCode::InvalidPath, reason + " ('" + std::string(relative) + "')");

        VirtualPath path;
        path.m_Mount = m_Mount;
        path.m_Relative = JoinSegments(segments);
        return path;
    }

    VirtualPath VirtualPath::operator/(std::string_view relative) const
    {
        auto joined = Join(relative);
        if (joined)
            return std::move(joined.Value());

        VirtualPath invalid;
        invalid.m_Error = joined.GetError().message;
        return invalid;
    }

    bool VirtualPath::IsUnder(const VirtualPath& ancestor) const
    {
        if (!IsValid() || !ancestor.IsValid() || m_Mount != ancestor.m_Mount)
            return false;
        if (ancestor.m_Relative.empty())
            return true;
        if (m_Relative.size() < ancestor.m_Relative.size())
            return false;
        if (m_Relative.compare(0, ancestor.m_Relative.size(), ancestor.m_Relative) != 0)
            return false;
        return m_Relative.size() == ancestor.m_Relative.size() ||
            m_Relative[ancestor.m_Relative.size()] == '/';
    }
}
