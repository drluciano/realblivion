#include "startup.h"
#include <windows.h>
#include <bit>
#include <cstdio>
#include <cstring>
#include <string_view>

namespace {
unsigned markers = 0;
std::string_view lastMarker;

void collect(const char* message)
{
    ++markers;
    lastMarker = message;
}

// Exercise identical control inputs against the test sink and the DLL export.
template<class Load>
bool exercise(Load load)
{
    OBSEInterface good{};
    good.obse64Version = 0x00020020;
    good.runtimeVersion = 0x12000690;
    good.interfaceVersion = 1;

    auto editor = good;
    editor.isEditor = 1;
    auto wrongGame = good;
    wrongGame.runtimeVersion = 0x12000660;
    auto wrongExtender = good;
    wrongExtender.obse64Version = 0x00020010;
    auto wrongInterface = good;
    wrongInterface.interfaceVersion = 0;

    return !load(nullptr) && !load(&editor) && !load(&wrongGame) &&
           !load(&wrongExtender) && !load(&wrongInterface) &&
           load(&good) && load(&good) && !load(&wrongGame);
}

bool checkModule(HMODULE module)
{
    const auto* version = std::bit_cast<const OBSEPluginVersionData*>(
        GetProcAddress(module, "OBSEPlugin_Version"));
    const auto load = std::bit_cast<_OBSEPlugin_Load>(GetProcAddress(module, "OBSEPlugin_Load"));
    const OBSEPluginVersionData expected{
        .dataVersion = 1,
        .pluginVersion = 1,
        .name = "RealblivionProbe",
        .author = "Realblivion",
        .addressIndependence = 0,
        .structureIndependence = 1,
        .compatibleVersions = {0x12000690, 0},
        .seVersionRequired = 0x00020020,
    };
    static_assert(sizeof(expected) == 1116);
    return version && std::memcmp(version, &expected, sizeof(expected)) == 0 &&
           !GetProcAddress(module, "OBSEPlugin_Preload") && load && exercise(load);
}
}

int wmain(int argc, wchar_t** argv)
{
    if (argc != 2) return 1;

    realblivion::Startup startup;
    bool rejectedWithoutMarker = true;
    auto simulatedLoad = [&](const OBSEInterface* host) {
        const auto before = markers;
        const bool result = startup.load(host, collect);
        if (!result && markers != before) rejectedWithoutMarker = false;
        return result;
    };
    if (!exercise(simulatedLoad) || !rejectedWithoutMarker ||
        markers != 1 || lastMarker != "REALBLIVION RB-002 startup\n") {
        std::puts("FAIL: startup filter or marker count");
        return 1;
    }

    HMODULE module = LoadLibraryW(argv[1]);
    if (!module) {
        std::printf("FAIL: LoadLibraryW error %lu\n", GetLastError());
        return 1;
    }
    const bool passed = checkModule(module);
    if (!FreeLibrary(module) || GetModuleHandleW(argv[1]) || !passed) {
        std::puts("FAIL: metadata, DLL entry point, or unload");
        return 1;
    }
    std::puts("PASS: one marker at test sink, DLL exports, load controls, unload");
    return 0;
}
