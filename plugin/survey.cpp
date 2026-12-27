#include "survey.h"
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <memory>

namespace {
using namespace rb::survey;
std::atomic_flag sampled{};

struct LocalReader {
    ULONGLONG start = GetTickCount64();
    bool expired() const { return GetTickCount64() - start >= 250; }
    bool operator()(Address address, void* destination, size_t size) const {
        SIZE_T copied{};
        return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address),
            destination, size, &copied) && copied == size;
    }
};

bool matchesImage(LocalReader& read, Address base) {
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS64 nt{};
    return base && read(base, &dos, sizeof(dos)) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
        dos.e_lfanew > 0 && dos.e_lfanew < 4096 &&
        read(base + dos.e_lfanew, &nt, sizeof(nt)) && nt.Signature == IMAGE_NT_SIGNATURE &&
        nt.FileHeader.Machine == IMAGE_FILE_MACHINE_AMD64 &&
        nt.FileHeader.TimeDateStamp == 0xf19077a4 &&
        nt.OptionalHeader.SizeOfImage == 0x09e1e000;
}

void writeReport(const Result& result, ULONGLONG elapsed) {
    std::string text = "RealblivionSurvey 1\nstatus " + std::string(result.status) +
        "\nexamined " + std::to_string(result.examined) +
        "\nunreadable " + std::to_string(result.unreadable) +
        "\nelapsed_ms " + std::to_string(elapsed) + "\n";
    for (const auto& label : result.owners) text += "candidate " + label + "\n";
    PWSTR documents = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &documents))) return;
    std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> holder(documents, CoTaskMemFree);
    FILETIME fileTime{};
    GetSystemTimeAsFileTime(&fileTime);
    const auto id = (static_cast<ULONGLONG>(fileTime.dwHighDateTime) << 32) | fileTime.dwLowDateTime;
    const auto path = std::filesystem::path(documents) /
        L"My Games/Oblivion Remastered/OBSE/Logs" / (L"RealblivionSurvey-" + std::to_wstring(id) + L".txt");
    const auto file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    DWORD bytes{};
    const auto ok = WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &bytes, nullptr);
    CloseHandle(file);
    if (!ok || bytes != text.size()) OutputDebugStringA("RealblivionSurvey incomplete output\n");
}

void onEvent(OBSEMessagingInterface::Message* message) noexcept {
    if (!dataLoaded(message) || sampled.test_and_set()) return;
    try {
        const auto base = reinterpret_cast<Address>(GetModuleHandleW(nullptr));
        LocalReader reader;
        Result result;
        result.status = "unsupported-image";
        if (matchesImage(reader, base)) result = Snapshot(reader, base).collect();
        writeReport(result, GetTickCount64() - reader.start);
    } catch (...) { OutputDebugStringA("RealblivionSurvey unavailable\n"); }
}
}

extern "C" {
__declspec(dllexport) constinit OBSEPluginVersionData OBSEPlugin_Version{
    .dataVersion = OBSEPluginVersionData::kVersion,
    .pluginVersion = 1,
    .name = "RealblivionSurvey",
    .author = "Realblivion",
    .addressIndependence = 0,
    .structureIndependence = 0,
    .compatibleVersions = {realblivion::gameVersion, 0},
    .seVersionRequired = realblivion::extenderVersion,
};

__declspec(dllexport) bool OBSEPlugin_Load(const OBSEInterface* host) noexcept {
    return rb::survey::listen(host, onEvent);
}
}
