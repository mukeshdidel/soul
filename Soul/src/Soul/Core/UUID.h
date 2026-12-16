#pragma once

#include <compare>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace Soul
{
    // 128-bit identifier. Generate() produces a random (version 4) UUID.
    class UUID
    {
    public:
        UUID() = default;

        static UUID Generate();
        static std::optional<UUID> Parse(std::string_view text);

        std::string ToString() const; // xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx (lowercase)
        bool IsNull() const { return m_High == 0 && m_Low == 0; }

        std::uint64_t High() const { return m_High; }
        std::uint64_t Low() const { return m_Low; }

        friend bool operator==(const UUID&, const UUID&) = default;
        friend auto operator<=>(const UUID&, const UUID&) = default;

    private:
        std::uint64_t m_High = 0;
        std::uint64_t m_Low = 0;
    };
}

template <>
struct std::hash<Soul::UUID>
{
    std::size_t operator()(const Soul::UUID& id) const noexcept
    {
        return static_cast<std::size_t>(id.High() ^ (id.Low() * 0x9E3779B97F4A7C15ull));
    }
};
