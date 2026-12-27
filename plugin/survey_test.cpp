#include "survey.h"
#include <bit>
#include <cstring>
#include <cstdio>
#include <windows.h>

namespace {
using namespace rb::survey;
constexpr Address list = 0x10000, slots = 0x20000, blockAddr = 0x30000;
constexpr Address functionType = 0x40000, classType = 0x40100, ownerAddr = 0x40200, fnAddr = 0x40300;

struct Fixture {
    std::map<Address, std::vector<unsigned char>> fields;
    bool timeout = false, changing = false;
    unsigned tables = 0;
    bool expired() const { return timeout; }
    bool operator()(Address p, void* dest, size_t n) {
        if (!fields.contains(p) || fields.at(p).size() != n) return false;
        std::memcpy(dest, fields.at(p).data(), n);
        if (p == objectRva + 16 && ++tables > 1 && changing) ++static_cast<Table*>(dest)->count;
        return true;
    }
    template<class T> void set(Address p, T v) {
        auto& target = fields[p];
        target.resize(sizeof(T));
        std::memcpy(target.data(), &v, sizeof(T));
    }
    void name(U32 id, std::string_view s) {
        set(blockAddr + id * 2, static_cast<std::uint16_t>(s.size() << 6));
        fields[blockAddr + id * 2 + 2] = std::vector<unsigned char>(s.begin(), s.end());
    }
    Fixture() {
        set(namesRva, Pool{0, 0, 4096});
        set(namesRva + 16, blockAddr);
        set(objectRva + 16, Table{list, 0, 65536, 4, 1, 1});
        set(list, slots);
        name(0, "None"); name(20, "Function"); name(40, "Class");
        name(60, "SyntheticActor"); name(80, "GetHealth");
        set(functionType, Header{0, 0, 0, classType, 20, 0, 0});
        set(classType, Header{0, 0, 1, classType, 40, 0, 0});
        set(ownerAddr, Header{0, 0, 2, classType, 60, 0, 0});
        set(fnAddr, Header{0, 0, 3, functionType, 80, 0, ownerAddr});
        U32 i = 0;
        for (auto p : {functionType, classType, ownerAddr, fnAddr})
            set(slots + sizeof(Slot) * i++, Slot{p, 0, 0, 1, 0});
    }
};

OBSEMessagingInterface::EventCallback handler{};
OBSEMessagingInterface bus{};
bool subscribe(PluginHandle h, const char* sender, OBSEMessagingInterface::EventCallback cb) {
    if (h != 1 || sender != "OBSE"sv) return false;
    handler = cb;
    return true;
}
bool checkHost(HMODULE mod) {
    const auto load = std::bit_cast<_OBSEPlugin_Load>(GetProcAddress(mod, "OBSEPlugin_Load"));
    const auto* version = std::bit_cast<const OBSEPluginVersionData*>(GetProcAddress(mod, "OBSEPlugin_Version"));
    if (!load || !version || version->name != "RealblivionSurvey"sv ||
        version->compatibleVersions[0] != realblivion::gameVersion || version->structureIndependence ||
        version->seVersionRequired != realblivion::extenderVersion || load(nullptr)) return false;
    OBSEInterface h{};
    h.runtimeVersion = realblivion::gameVersion;
    h.obse64Version = realblivion::extenderVersion;
    h.interfaceVersion = 1;
    if (load(&h)) return false;
    h.GetPluginHandle = []() -> PluginHandle { return 1; };
    h.QueryInterface = [](U32 id) -> void* { return id == kInterface_Messaging ? &bus : nullptr; };
    if (load(&h)) return false;
    bus.interfaceVersion = 1;
    bus.RegisterListener = subscribe;
    h.isEditor = 1;
    if (load(&h)) return false;
    h.isEditor = 0;
    h.runtimeVersion -= 1;
    if (load(&h)) return false;
    h.runtimeVersion += 1;
    if (!load(&h) || !handler) return false;
    OBSEMessagingInterface::Message m{"OBSE", 2, 0, nullptr};
    if (!dataLoaded(&m)) return false;
    m.sender = "other";
    handler(&m);
    if (dataLoaded(&m)) return false;
    m.sender = "OBSE"; m.type = 1;
    handler(&m);
    return !dataLoaded(&m) && !dataLoaded(nullptr);
}
}

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 1;
    HMODULE dll = LoadLibraryW(argv[1]);
    if (!dll || !checkHost(dll) || !FreeLibrary(dll)) return 2;
    for (int scenario = 0; scenario <= 9; ++scenario) {
        Fixture f;
        switch (scenario) {
        case 1: f.name(0, "Bad"); break;
        case 2: f.set(namesRva, Pool{0, 8192, 10}); break;
        case 3: f.set(objectRva + 16, Table{list, 0, 8, 99, 1, 1}); break;
        case 4: f.name(80, "Unrelated"); break;
        case 5: f.name(60, "Bad\nLine"); break;
        case 6: f.fields.erase(ownerAddr); break;
        case 7: f.set(slots + 2 * sizeof(Slot), Slot{}); break;
        case 8: f.changing = true; break;
        case 9: f.timeout = true; break;
        }
        const auto r = Snapshot(f, 0).collect();
        if (!scenario && (r.status != "snapshot" || r.owners.size() != 1 ||
            r.owners[0] != "SyntheticActor.GetHealth")) return 3;
        if (scenario && !r.owners.empty()) return 4;
        if (scenario == 8 && r.status != "table-changed") return 5;
        if (scenario == 9 && r.status != "partial-snapshot") return 6;
    }
    std::puts("PASS listener, synthetic class/function identity and unavailable data");
}
