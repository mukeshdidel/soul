#include <Soulpch.h>
#include <Soul/Core/UUID.h>



namespace Soul
{
    namespace
    {
        int HexValue(char c)
        {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        }
    }

    UUID UUID::Generate()
    {
        thread_local std::mt19937_64 rng = []
            {
                std::random_device device;
                std::seed_seq seed{ device(), device(), device(), device() };
                return std::mt19937_64(seed);
            }();

        UUID id;
        id.m_High = rng();
        id.m_Low = rng();

        // RFC 4122: version 4 and variant 10xx.
        id.m_High = (id.m_High & ~0xF000ull) | 0x4000ull;
        id.m_Low = (id.m_Low & ~(0xC000ull << 48)) | (0x8000ull << 48);
        return id;
    }

    std::optional<UUID> UUID::Parse(std::string_view text)
    {
        if (text.size() != 36)
            return std::nullopt;

        UUID id;
        int nibbleIndex = 0;
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            if (i == 8 || i == 13 || i == 18 || i == 23)
            {
                if (text[i] != '-')
                    return std::nullopt;
                continue;
            }

            const int value = HexValue(text[i]);
            if (value < 0)
                return std::nullopt;

            if (nibbleIndex < 16)
                id.m_High = (id.m_High << 4) | static_cast<std::uint64_t>(value);
            else
                id.m_Low = (id.m_Low << 4) | static_cast<std::uint64_t>(value);
            ++nibbleIndex;
        }
        return id;
    }

    std::string UUID::ToString() const
    {
        static constexpr char digits[] = "0123456789abcdef";
        std::string out;
        out.reserve(36);

        for (int i = 0; i < 32; ++i)
        {
            if (i == 8 || i == 12 || i == 16 || i == 20)
                out.push_back('-');

            const std::uint64_t source = i < 16 ? m_High : m_Low;
            const int shift = (15 - (i % 16)) * 4;
            out.push_back(digits[(source >> shift) & 0xF]);
        }
        return out;
    }
}
