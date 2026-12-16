
#pragma once

#include "Soul/Core/Base.h"
#include "Soul/Core/Log.h"

#ifdef SOUL_ENABLE_ASSERTS

#define SOUL_ASSERT(check, ...) \
        { \
            if (!(check)) \
            { \
                SOUL_ERROR("Assertion failed: {}", ##__VA_ARGS__); \
                SOUL_DEBUGBREAK(); \
            } \
        }

#define SOUL_CORE_ASSERT(check, ...) \
        { \
            if (!(check)) \
            { \
                SOUL_CORE_ERROR("Assertion failed: {}", ##__VA_ARGS__); \
                SOUL_DEBUGBREAK(); \
            } \
        }

#else

#define SOUL_ASSERT(...)
#define SOUL_CORE_ASSERT(...)

#endif
