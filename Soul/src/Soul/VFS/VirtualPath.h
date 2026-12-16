#pragma once

#include "Soul/Core/Result.h"

#include <compare>
#include <functional>
#include <string>
#include <string_view>

namespace Soul
{
    // A normalised virtual path of the form "mount://relative/path".
    //
    // Construction never throws. A path built from invalid text is "invalid"
    // (IsValid() == false) and GetError() explains why; the Vfs rejects invalid paths.
    // Use Parse() when you want the error as a Result.
    //
    // Normalisation: '\' -> '/', empty and '.' segments removed, '..' resolved lexically.
    // A '..' that would climb above the mount root makes the path INVALID (never clamped).
    // Comparison is case-sensitive; the mount name is lower-cased.
    class VirtualPath
    {
    public:
        VirtualPath() = default;
        VirtualPath(std::string_view text);                 // implicit on purpose: vfs.Open("project://a.txt", ...)
        VirtualPath(const std::string& text) : VirtualPath(std::string_view(text)) {}
        VirtualPath(const char* text) : VirtualPath(std::string_view(text ? text : "")) {}

        static Result<VirtualPath> Parse(std::string_view text);
        static Result<VirtualPath> Make(std::string_view mount, std::string_view relativePath);

        static bool IsValidMountName(std::string_view name);
        static std::string NormalizeMountName(std::string_view name); // lower-case

        bool IsValid() const { return !m_Mount.empty(); }
        const std::string& GetError() const { return m_Error; }

        const std::string& GetMount() const { return m_Mount; }               // "project"
        const std::string& GetRelativePath() const { return m_Relative; }     // "Assets/Models/Character.glb"
        std::string ToString() const;                                         // "project://Assets/Models/Character.glb"
        bool IsMountRoot() const { return IsValid() && m_Relative.empty(); }

        std::string GetFileName() const;   // "Character.glb"
        std::string GetStem() const;       // "Character"
        std::string GetExtension() const;  // ".glb" (empty if none)
        VirtualPath GetParent() const;     // the mount root's parent is the mount root

        // Join with a relative path. The suffix must be relative (no scheme, no leading '/')
        // and may not escape: Join("../x") on "project://a" is fine, on "project://" it is an error.
        Result<VirtualPath> Join(std::string_view relative) const;
        VirtualPath operator/(std::string_view relative) const; // invalid path on failure

        // True if *this equals ancestor or lies below it (component-wise, same mount).
        bool IsUnder(const VirtualPath& ancestor) const;

        friend bool operator==(const VirtualPath& a, const VirtualPath& b)
        {
            return a.m_Mount == b.m_Mount && a.m_Relative == b.m_Relative;
        }
        friend std::strong_ordering operator<=>(const VirtualPath& a, const VirtualPath& b)
        {
            if (auto c = a.m_Mount <=> b.m_Mount; c != 0) return c;
            return a.m_Relative <=> b.m_Relative;
        }

    private:
        std::string m_Mount;
        std::string m_Relative;
        std::string m_Error;
    };
}

template <>
struct std::hash<Soul::VirtualPath>
{
    std::size_t operator()(const Soul::VirtualPath& p) const noexcept
    {
        return std::hash<std::string>{}(p.GetMount()) * 31u + std::hash<std::string>{}(p.GetRelativePath());
    }
};
