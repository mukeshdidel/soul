#pragma once

#include <cassert>
#include <string>
#include <utility>
#include <variant>

namespace Soul
{
    enum class ErrorCode
    {
        InvalidArgument,
        InvalidPath,
        InvalidMount,
        MountNotFound,
        MountExists,
        NotFound,
        AlreadyExists,
        NotADirectory,
        IsADirectory,
        ReadOnly,
        AccessDenied,
        IoError,
        NotSupported,
        ParseError,
        UnsupportedVersion,
        InvalidProject,
        InvalidState
    };

    const char* ToString(ErrorCode code);

    struct Error
    {
        ErrorCode code = ErrorCode::IoError;
        std::string message;
    };

    inline Error MakeError(ErrorCode code, std::string message)
    {
        return Error{ code, std::move(message) };
    }

    // Result<T>: either a value or an Error. Marked [[nodiscard]] so failures cannot be silently dropped.
    template <typename T>
    class [[nodiscard]] Result
    {
    public:
        Result(T value) : m_Data(std::move(value)) {}
        Result(Error error) : m_Data(std::move(error)) {}

        bool HasValue() const { return m_Data.index() == 0; }
        explicit operator bool() const { return HasValue(); }

        T& Value()& { assert(HasValue()); return std::get<0>(m_Data); }
        const T& Value() const& { assert(HasValue()); return std::get<0>(m_Data); }
        T&& Value()&& { assert(HasValue()); return std::get<0>(std::move(m_Data)); }

        T& operator*()& { return Value(); }
        const T& operator*() const& { return Value(); }
        T* operator->() { return &Value(); }
        const T* operator->() const { return &Value(); }

        const Error& GetError() const { assert(!HasValue()); return std::get<1>(m_Data); }

        T ValueOr(T fallback) const { return HasValue() ? std::get<0>(m_Data) : std::move(fallback); }

    private:
        std::variant<T, Error> m_Data;
    };

    template <>
    class [[nodiscard]] Result<void>
    {
    public:
        Result() = default;
        Result(Error error) : m_Error(std::move(error)), m_Failed(true) {}

        bool HasValue() const { return !m_Failed; }
        explicit operator bool() const { return HasValue(); }

        const Error& GetError() const { assert(m_Failed); return m_Error; }

    private:
        Error m_Error;
        bool m_Failed = false;
    };

    // Result without a value: success or an Error.
    using Status = Result<void>;
}
