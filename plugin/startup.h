#pragma once

#include <atomic>
#include <cstddef>
#include <obse64/PluginAPI.h>

#if !defined(_M_X64) || defined(_M_ARM64EC)
#error RealblivionProbe requires an x64 build.
#endif

namespace realblivion {

// OBSE64 0.2.2's CMake runtime definition. The named 105 macro packs 102.
inline constexpr std::uint32_t gameVersion = 0x12000690;
inline constexpr std::uint32_t extenderVersion = 0x00020020;

class Startup {
    std::atomic_flag marked{};

public:
    bool load(const OBSEInterface* host, void (*emit)(const char*)) noexcept
    {
        if (!host || host->isEditor || host->interfaceVersion != OBSEInterface::kInterfaceVersion ||
            host->runtimeVersion != gameVersion || host->obse64Version != extenderVersion) {
            return false;
        }
        if (!marked.test_and_set()) {
            emit("REALBLIVION RB-002 startup\n");
        }
        return true;
    }
};

} // namespace realblivion
