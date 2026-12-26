#include "startup.h"
#include <windows.h>

namespace {
constinit realblivion::Startup startup;
}

extern "C" {

// The extender reads this export from the mapped image before executing any code.
__declspec(dllexport) constinit OBSEPluginVersionData OBSEPlugin_Version{
    .dataVersion = OBSEPluginVersionData::kVersion,
    .pluginVersion = 1,
    .name = "RealblivionProbe",
    .author = "Realblivion",
    .addressIndependence = 0,
    .structureIndependence = OBSEPluginVersionData::kStructureIndependence_NoStructs,
    .compatibleVersions = {realblivion::gameVersion, 0},
    .seVersionRequired = realblivion::extenderVersion,
};

__declspec(dllexport) bool OBSEPlugin_Load(const OBSEInterface* host) noexcept
{
    return startup.load(host, OutputDebugStringA);
}

}
