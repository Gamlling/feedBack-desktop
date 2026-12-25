#pragma once
#include <cstdlib>
#include <cstring>

namespace slopsmith {
// Opt-in through the dedicated launcher. Normal launches retain stock routing.
inline bool gp50ProfileEnabled() noexcept
{
    const char* value = std::getenv("FEEDBACK_GP50_SPLIT");
    return value != nullptr && std::strcmp(value, "1") == 0;
}
}
