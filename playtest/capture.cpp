#include "trial.h"
#include <windows.h>
#include <timeapi.h>
#include <d3d11.h>
#include <wincodec.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cstring>

namespace fs = std::filesystem;
namespace cap = winrt::Windows::Graphics::Capture;
namespace dx = winrt::Windows::Graphics::DirectX;
using winrt::check_hresult;
using winrt::com_ptr;

namespace {
rb::Time clockTime() {
    static const auto hz = [] {
        LARGE_INTEGER f{};
        QueryPerformanceFrequency(&f);
        return f.QuadPart;
    }();
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    return (now.QuadPart / hz) * 10000000 + (now.QuadPart % hz) * 10000000 / hz;
}

struct Resolution { UINT width, height; };

// Copy only the window's content rectangle. Downsample on GPU before CPU readback.
class Pixels {
    com_ptr<ID3D11Device> gpu;
    com_ptr<ID3D11DeviceContext> context;
    com_ptr<ID3D11Texture2D> pyramid, staging;
    com_ptr<ID3D11ShaderResourceView> view;
    UINT level = 0;
    Resolution source;
public:
    Resolution saved;
    dx::Direct3D11::IDirect3DDevice device{nullptr};

    explicit Pixels(Resolution size, D3D_DRIVER_TYPE driver = D3D_DRIVER_TYPE_HARDWARE)
        : source(size), saved(size) {
        if (!size.width || !size.height || size.width > 8192 || size.height > 8192)
            throw std::runtime_error("Unsupported window size.");
        while (saved.width > 1600 || saved.height > 1000) {
            saved.width /= 2;
            saved.height /= 2;
            ++level;
        }
        check_hresult(D3D11CreateDevice(nullptr, driver, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            nullptr, 0, D3D11_SDK_VERSION, gpu.put(), nullptr, context.put()));
        com_ptr<IInspectable> native;
        check_hresult(CreateDirect3D11DeviceFromDXGIDevice(gpu.as<IDXGIDevice>().get(), native.put()));
        device = native.as<dx::Direct3D11::IDirect3DDevice>();
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = size.width;
        desc.Height = size.height;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.ArraySize = 1;
        desc.MipLevels = 1;
        if (level) {
            desc.MipLevels += level;
            desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
            desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
            check_hresult(gpu->CreateTexture2D(&desc, nullptr, pyramid.put()));
            check_hresult(gpu->CreateShaderResourceView(pyramid.get(), nullptr, view.put()));
        }
        desc.Width = saved.width;
        desc.Height = saved.height;
        desc.MipLevels = 1;
        desc.Usage = D3D11_USAGE_STAGING;
        desc.BindFlags = desc.MiscFlags = 0;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        check_hresult(gpu->CreateTexture2D(&desc, nullptr, staging.put()));
    }

    rb::Frame read(ID3D11Texture2D* texture, rb::Time time) {
        D3D11_TEXTURE2D_DESC desc{};
        texture->GetDesc(&desc);
        if (desc.Width < source.width || desc.Height < source.height ||
            desc.Format != DXGI_FORMAT_B8G8R8A8_UNORM)
            throw std::runtime_error("Unexpected frame dimensions or format.");
        D3D11_BOX rect{0, 0, 0, source.width, source.height, 1};
        context->CopySubresourceRegion(level ? pyramid.get() : staging.get(), 0, 0, 0, 0, texture, 0, &rect);
        if (level) {
            context->GenerateMips(view.get());
            context->CopySubresourceRegion(staging.get(), 0, 0, 0, 0, pyramid.get(), level, nullptr);
        }
        const UINT stride = saved.width * 4;
        rb::Frame image{time, std::vector<unsigned char>(stride * saved.height)};
        D3D11_MAPPED_SUBRESOURCE map{};
        check_hresult(context->Map(staging.get(), 0, D3D11_MAP_READ, 0, &map));
        for (UINT y = 0; y < saved.height; ++y)
            std::memcpy(image.bgra.data() + y * stride,
                static_cast<const unsigned char*>(map.pData) + y * map.RowPitch, stride);
        context->Unmap(staging.get(), 0);
        return image;
    }

    rb::Frame synthetic() {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = source.width;
        desc.Height = source.height;
        desc.ArraySize = desc.MipLevels = desc.SampleDesc.Count = 1;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        std::vector<UINT> solid(desc.Width * desc.Height, 0xff204080);
        D3D11_SUBRESOURCE_DATA data{solid.data(), desc.Width * 4, 0};
        com_ptr<ID3D11Texture2D> texture;
        check_hresult(gpu->CreateTexture2D(&desc, &data, texture.put()));
        return read(texture.get(), clockTime());
    }
};

void jpeg(IWICImagingFactory* wic, IStream* file, Resolution size, const rb::Frame& src) {
    com_ptr<IWICBitmapEncoder> encoder;
    check_hresult(wic->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, encoder.put()));
    check_hresult(encoder->Initialize(file, WICBitmapEncoderNoCache));
    com_ptr<IWICBitmapFrameEncode> frame;
    check_hresult(encoder->CreateNewFrame(frame.put(), nullptr));
    check_hresult(frame->Initialize(nullptr));
    check_hresult(frame->SetSize(size.width, size.height));
    auto format = GUID_WICPixelFormat24bppBGR;
    check_hresult(frame->SetPixelFormat(&format));
    if (format != GUID_WICPixelFormat24bppBGR) throw std::runtime_error("Unavailable JPEG format.");
    const UINT bytes = 3 * size.width * size.height;
    std::vector<BYTE> rgb(bytes);
    for (UINT i = 0; i < bytes / 3; ++i)
        std::memcpy(rgb.data() + i * 3, src.bgra.data() + i * 4, 3);
    check_hresult(frame->WritePixels(size.height, size.width * 3, bytes, rgb.data()));
    check_hresult(frame->Commit());
    check_hresult(encoder->Commit());
}

void save(const fs::path& out, const rb::Pair& pair, Resolution size, IWICImagingFactory* wic) {
    if (!pair.done() || !fs::create_directory(out)) throw std::runtime_error("Need a fresh trial folder.");
    std::ofstream csv;
    csv.exceptions(std::ios::failbit | std::ios::badbit);
    csv.open(out / "frames.csv");
    csv << "swing,frame,us,bracket_us,release_us,down_us\n";
    const auto origin = pair.finished.front().firstDown;
    unsigned index = 0, trial = 0;
    for (const auto& swing : pair.finished) {
        ++trial;
        for (const auto& f : swing.frames) {
            com_ptr<IWICStream> stream;
            check_hresult(wic->CreateStream(stream.put()));
            check_hresult(stream->InitializeFromFilename((out / (std::to_string(index) + ".jpg")).c_str(),
                GENERIC_WRITE));
            jpeg(wic, stream.get(), size, f);
            csv << trial << ',' << index++ << ',' << (f.time - swing.firstDown) / 10 << ','
                << (swing.firstDown - swing.lastUp) / 10 << ',' << (swing.firstUp - swing.firstDown) / 10
                << ',' << (swing.firstDown - origin) / 10 << '\n';
        }
        std::cout << "Swing " << trial << " at " << (swing.firstDown - origin) / rb::ms
                  << " ms, " << swing.frames.size() << " frames.\n";
    }
    csv.close();
}

bool down(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }

DWORD owner(HWND hwnd) {
    DWORD id = 0;
    if (hwnd) GetWindowThreadProcessId(hwnd, &id);
    return id;
}

bool gameWindow(HWND window, const fs::path& exe) {
    if (!window || IsIconic(window) || !IsWindowVisible(window)) return false;
    const HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, owner(window));
    if (!process) return false;
    wchar_t name[32768]{};
    DWORD count = ARRAYSIZE(name);
    const bool valid = QueryFullProcessImageNameW(process, 0, name, &count) != 0;
    CloseHandle(process);
    return valid && _wcsicmp(name, exe.c_str()) == 0;
}

HWND waitForTest(const fs::path& exe) {
    const auto stop = clockTime() + 180000 * rb::ms;
    HWND previous = nullptr;
    bool game = false, released = false;
    while (clockTime() < stop) {
        const auto current = GetForegroundWindow();
        if (current != previous) {
            game = gameWindow(current, exe);
            previous = current;
            released = false;
        }
        if (game) {
            if (!down(VK_F8)) released = true;
            else if (released && !down(VK_LBUTTON) && gameWindow(current, exe)) return current;
        }
        Sleep(12);
    }
    throw std::runtime_error("Timed out waiting for F8 in Oblivion.");
}

void record(const fs::path& exe, const fs::path& folder, IWICImagingFactory* wic) {
    if (!cap::GraphicsCaptureSession::IsSupported()) throw std::runtime_error("Window capture unavailable.");
    std::cout << "Waiting up to 3 minutes. In Oblivion press F8, wait one second, miss once,\n"
                 "wait at least two seconds, then hit once. Stay in game two more seconds.\n"
                 "F8 again or switching away during capture discards the pair.\n" << std::flush;
    const auto window = waitForTest(exe);
    const auto pid = owner(window);
    auto interop = winrt::get_activation_factory<cap::GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
    cap::GraphicsCaptureItem item{nullptr};
    check_hresult(interop->CreateForWindow(window, winrt::guid_of<cap::GraphicsCaptureItem>(), winrt::put_abi(item)));
    const auto size = item.Size();
    Pixels pixels({static_cast<UINT>(size.Width), static_cast<UINT>(size.Height)});
    auto pool = cap::Direct3D11CaptureFramePool::CreateFreeThreaded(pixels.device,
        dx::DirectXPixelFormat::B8G8R8A8UIntNormalized, 3, size);
    auto session = pool.CreateCaptureSession(item);
    rb::Pair pair;
    const auto start = clockTime();
    bool released = false;
    if (!gameWindow(window, exe) || owner(window) != pid) throw std::runtime_error("Game window changed.");
    session.StartCapture();
    while (!pair.done()) {
        if (GetForegroundWindow() != window || owner(window) != pid || IsIconic(window))
            throw std::runtime_error("Game lost focus. Capture discarded.");
        if (!down(VK_F8)) released = true;
        else if (released) throw std::runtime_error("Cancelled. Capture discarded.");
        const bool attack = down(VK_LBUTTON);
        const auto now = clockTime();
        if (now - start > 30000 * rb::ms) throw std::runtime_error("30 second timeout. Capture discarded.");
        pair.poll(now, attack);
        if (auto frame = pool.TryGetNextFrame()) {
            const auto t = frame.SystemRelativeTime().count();
            if (t < start - 100 * rb::ms || t > now + 100 * rb::ms)
                throw std::runtime_error("Capture and input clocks disagree.");
            if (frame.ContentSize() != size) throw std::runtime_error("Window resized. Capture discarded.");
            if (pair.wanted(t)) {
                auto access = frame.Surface().as<Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>();
                com_ptr<ID3D11Texture2D> texture;
                check_hresult(access->GetInterface(__uuidof(ID3D11Texture2D), texture.put_void()));
                pair.add(pixels.read(texture.get(), t));
            }
            frame.Close();
        } else Sleep(1);
    }
    session.Close();
    pool.Close();
    std::cout << "Capture stopped. Encoding both swings locally.\n" << std::flush;
    save(folder, pair, pixels.saved, wic);
}

void require(bool ok) { if (!ok) throw std::runtime_error("Synthetic trial failed."); }

void selfTest(IWICImagingFactory* wic, const wchar_t* fixture) {
    for (auto width : {64u, 1920u, 3840u}) {
        Pixels pixels({width, 64}, D3D_DRIVER_TYPE_WARP);
        const auto f = pixels.synthetic();
        require(f.bgra.size() == pixels.saved.width * pixels.saved.height * 4);
        require(f.bgra.at(0) == 128 && f.bgra.at(1) == 64 && f.bgra.at(2) == 32);
        com_ptr<IStream> stream;
        check_hresult(CreateStreamOnHGlobal(nullptr, TRUE, stream.put()));
        jpeg(wic, stream.get(), pixels.saved, f);
        STATSTG stat{};
        check_hresult(stream->Stat(&stat, STATFLAG_NONAME));
        require(stat.cbSize.QuadPart > 100);
    }
    rb::Pair pair;
    for (int i = 1; !pair.done() && i < 5000; ++i) {
        pair.poll(i * rb::ms, (i >= 500 && i < 550) || (i >= 3000 && i < 3065));
        if (i % 16 == 0) pair.add({i * rb::ms, {}});
    }
    require(pair.done() && pair.finished[1].firstUp == 3065 * rb::ms);
    if (fixture) {
        for (auto& swing : pair.finished)
            for (auto& f : swing.frames)
                f.bgra.assign(64 * 36 * 4, static_cast<BYTE>((f.time / rb::ms) % 256));
        save(fixture, pair, {64, 36}, wic);
    }
    for (auto& s : pair.finished) {
        require(s.frames.size() > 95 && s.frames.front().time < s.lastUp);
        require(s.frames.front().time >= s.firstDown - rb::before);
        require(s.frames.back().time >= s.firstDown + rb::after);
    }
    for (int failure : {0, 1, 2, 3}) {
        rb::Pair bad;
        bool rejected = false;
        try {
            for (int i = 1; i < 2000; ++i) {
                bad.poll(i * rb::ms, (i == 500 || (i == 700 && failure == 1) ||
                    (failure == 2 && i >= 500) || (failure == 0 && i == 1)));
                if (i % 16 == 0 && (failure != 3 || i == 400 || i >= 1900))
                    bad.add({i * rb::ms, {}});
            }
        } catch (const std::runtime_error&) { rejected = true; }
        require(rejected);
    }
    std::cout << "PASS synthetic D3D11, JPEG, paired swings and invalid controls\n";
}
}

int wmain(int argc, wchar_t** argv) {
    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        auto wic = winrt::create_instance<IWICImagingFactory>(CLSID_WICImagingFactory);
        if ((argc == 2 || argc == 3) && std::wstring_view(argv[1]) == L"--self-test") {
            selfTest(wic.get(), argc == 3 ? argv[2] : nullptr);
            return 0;
        }
        if (argc != 4 || std::wstring_view(argv[1]) != L"--capture" ||
            fs::path(argv[2]).filename() != L"OblivionRemastered-Win64-Shipping.exe")
            throw std::runtime_error("Run the playtest launcher from the project root.");
        const auto timer = timeBeginPeriod(1);
        try { record(argv[2], argv[3], wic.get()); }
        catch (...) { if (timer == 0) timeEndPeriod(1); throw; }
        if (timer == 0) timeEndPeriod(1);
        return 0;
    } catch (const winrt::hresult_error& error) {
        std::wcerr << L"Windows graphics error " << std::hex << error.code().value << L" "
                   << error.message().c_str() << L'\n';
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; }
    return 1;
}
