#include <Soulpch.h>
#include <Soul/Core/Result.h>

namespace Soul
{
    const char* ToString(ErrorCode code)
    {
        switch (code)
        {
        case ErrorCode::InvalidArgument:    return "InvalidArgument";
        case ErrorCode::InvalidPath:        return "InvalidPath";
        case ErrorCode::InvalidMount:       return "InvalidMount";
        case ErrorCode::MountNotFound:      return "MountNotFound";
        case ErrorCode::MountExists:        return "MountExists";
        case ErrorCode::NotFound:           return "NotFound";
        case ErrorCode::AlreadyExists:      return "AlreadyExists";
        case ErrorCode::NotADirectory:      return "NotADirectory";
        case ErrorCode::IsADirectory:       return "IsADirectory";
        case ErrorCode::ReadOnly:           return "ReadOnly";
        case ErrorCode::AccessDenied:       return "AccessDenied";
        case ErrorCode::IoError:            return "IoError";
        case ErrorCode::NotSupported:       return "NotSupported";
        case ErrorCode::ParseError:         return "ParseError";
        case ErrorCode::UnsupportedVersion: return "UnsupportedVersion";
        case ErrorCode::InvalidProject:     return "InvalidProject";
        case ErrorCode::InvalidState:       return "InvalidState";
        }
        return "Unknown";
    }
}
