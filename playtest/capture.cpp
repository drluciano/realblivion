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
struct RawFrame {
    rb::Time time;
    std::vector<unsigned char> bgra;
};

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

    RawFrame read(ID3D11Texture2D* texture, rb::Time time) {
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
        RawFrame image{time, std::vector<unsigned char>(stride * saved.height)};
        D3D11_MAPPED_SUBRESOURCE map{};
        check_hresult(context->Map(staging.get(), 0, D3D11_MAP_READ, 0, &map));
        for (UINT y = 0; y < saved.height; ++y)
            std::memcpy(image.bgra.data() + y * stride,
                static_cast<const unsigned char*>(map.pData) + y * map.RowPitch, stride);
        context->Unmap(staging.get(), 0);
        return image;
    }

    RawFrame synthetic() {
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

rb::Frame compress(IWICImagingFactory* wic, Resolution size, const RawFrame& src) {
    com_ptr<IStream> stream;
    check_hresult(CreateStreamOnHGlobal(nullptr, TRUE, stream.put()));
    com_ptr<IWICBitmapEncoder> encoder;
    check_hresult(wic->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, encoder.put()));
    check_hresult(encoder->Initialize(stream.get(), WICBitmapEncoderNoCache));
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
    STATSTG stat{};
    check_hresult(stream->Stat(&stat, STATFLAG_NONAME));
    if (!stat.cbSize.QuadPart || stat.cbSize.QuadPart > 16 * 1024 * 1024)
        throw std::runtime_error("Unexpected JPEG size.");
    rb::Frame result{src.time, std::vector<unsigned char>(stat.cbSize.LowPart)};
    check_hresult(stream->Seek({}, STREAM_SEEK_SET, nullptr));
    ULONG copied{};
    check_hresult(stream->Read(result.jpeg.data(), stat.cbSize.LowPart, &copied));
    if (copied != stat.cbSize.LowPart) throw std::runtime_error("Incomplete JPEG.");
    return result;
}

void save(const fs::path& out, const rb::Encounter& fight) {
    if (fight.presses.empty()) throw std::runtime_error("No left click sampled. Check the attack binding.");
    if (fight.frames.empty()) throw std::runtime_error("No game images. Try borderless windowed mode.");
    if (!fs::create_directory(out)) throw std::runtime_error("Need a fresh trial folder.");
    const auto origin = fight.presses.front().firstDown;
    std::ofstream inputs, frames;
    inputs.exceptions(std::ios::failbit | std::ios::badbit);
    frames.exceptions(std::ios::failbit | std::ios::badbit);
    inputs.open(out / "presses.csv");
    inputs << "down_us,bracket_us,release_us\n";
    for (const auto& p : fight.presses) {
        inputs << (p.firstDown - origin) / 10 << ',' << (p.firstDown - p.lastUp) / 10 << ','
               << (p.firstUp ? (p.firstUp - p.firstDown) / 10 : -1) << '\n';
    }
    inputs.close();
    frames.open(out / "frames.csv");
    frames << "frame,us\n";
    unsigned index = 0;
    for (const auto& f : fight.frames) {
        std::ofstream image;
        image.exceptions(std::ios::failbit | std::ios::badbit);
        image.open(out / (std::to_string(index) + ".jpg"), std::ios::binary);
        image.write(reinterpret_cast<const char*>(f.jpeg.data()), static_cast<std::streamsize>(f.jpeg.size()));
        image.close();
        frames << index++ << ',' << (f.time - origin) / 10 << '\n';
    }
    frames.close();
    std::cout << "Saved " << fight.presses.size() << " button presses and " << index << " unique images.\n";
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
    std::cout << "In Oblivion press F8 within 3 minutes. Wait a second, swing wide, then fight normally.\n"
                 "Stay in the game for two seconds after the fight. F8 again or losing focus cancels.\n"
                 "Recording stops after a pause following two or more clicks, or at 30 seconds.\n" << std::flush;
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
    rb::Encounter fight;
    const auto start = clockTime();
    bool released = false;
    if (!gameWindow(window, exe) || owner(window) != pid) throw std::runtime_error("Game window changed.");
    session.StartCapture();
    while (!fight.done()) {
        if (GetForegroundWindow() != window || owner(window) != pid || IsIconic(window))
            throw std::runtime_error("Game lost focus. No images saved.");
        if (!down(VK_F8)) released = true;
        else if (released) throw std::runtime_error("Cancelled. No images saved.");
        const bool attack = down(VK_LBUTTON);
        const auto now = clockTime();
        if (now - start > 30000 * rb::ms) break;
        fight.poll(now, attack);
        if (auto frame = pool.TryGetNextFrame()) {
            const auto t = frame.SystemRelativeTime().count();
            if (t < start - 100 * rb::ms || t > now + 100 * rb::ms)
                throw std::runtime_error("Capture and input clocks disagree.");
            if (frame.ContentSize() != size) throw std::runtime_error("Window resized. No images saved.");
            if (fight.wanted(t)) {
                auto access = frame.Surface().as<Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>();
                com_ptr<ID3D11Texture2D> texture;
                check_hresult(access->GetInterface(__uuidof(ID3D11Texture2D), texture.put_void()));
                fight.add(compress(wic, pixels.saved, pixels.read(texture.get(), t)));
            }
            frame.Close();
        } else Sleep(1);
    }
    session.Close();
    pool.Close();
    if (!fight.done() || fight.limited()) std::cout << "Capture limit reached. Check the final window.\n";
    save(folder, fight);
}

void require(bool ok) { if (!ok) throw std::runtime_error("Synthetic trial failed."); }

rb::Encounter simulate(const std::vector<int>& clicks, int steps, int duration = 50) {
    rb::Encounter fight;
    for (int i = 1; !fight.done() && i <= steps; ++i) {
        bool attack = false;
        for (int click : clicks) if (i >= click && i < click + duration) attack = true;
        fight.poll(i * rb::ms, attack);
        if (i % 16 == 0) fight.add({i * rb::ms, {}});
    }
    return fight;
}

void selfTest(IWICImagingFactory* wic, const wchar_t* fixture) {
    for (auto width : {64u, 1920u, 3840u}) {
        Pixels pixels({width, 64}, D3D_DRIVER_TYPE_WARP);
        const auto f = pixels.synthetic();
        require(f.bgra.size() == pixels.saved.width * pixels.saved.height * 4);
        require(f.bgra.at(0) == 128 && f.bgra.at(1) == 64 && f.bgra.at(2) == 32);
        const auto result = compress(wic, pixels.saved, f);
        require(result.jpeg.size() > 100 && result.jpeg[0] == 255 && result.jpeg[1] == 216);
    }
    const auto isolated = simulate({500, 3000}, 5000);
    require(isolated.done() && isolated.presses.size() == 2 && isolated.frames.size() == 208);
    for (const auto& f : isolated.frames)
        require(f.time <= 1904 * rb::ms || f.time >= 2750 * rb::ms);
    const std::vector<int> clicks{500, 3000, 3320, 3690, 3980, 4380};
    auto fight = simulate(clicks, 6000);
    require(fight.done() && fight.presses.size() == clicks.size());
    for (size_t i = 0; i < clicks.size(); ++i) {
        const auto& p = fight.presses[i];
        require(p.firstDown == clicks[i] * rb::ms && p.firstUp == p.firstDown + 50 * rb::ms);
    }
    rb::Time previous{};
    for (const auto& f : fight.frames) {
        require(f.time > previous);
        previous = f.time;
    }
    require(previous >= fight.presses.back().firstDown + rb::after);
    require(fight.frames.front().time == 256 * rb::ms);
    require(simulate({500, 700, 940}, 3000).presses.size() == 3);
    require(simulate({}, 3000).frames.empty());
    require(!simulate({500}, 3000).done());
    const auto held = simulate({500, 3000}, 5000, 1800);
    require(held.done() && held.presses.back().firstUp == 0);
    const auto partial = simulate({50, 350}, 600);
    require(!partial.done() && partial.presses.size() == 2 && !partial.frames.empty());
    rb::Encounter capped;
    for (int i = 1; i <= 256; ++i) capped.poll(i * rb::ms, i % 2 == 0);
    require(capped.limited() && capped.presses.size() == 128);
    rb::Encounter stalled;
    stalled.poll(rb::ms, false);
    stalled.poll(500 * rb::ms, true);
    stalled.add({520 * rb::ms, {}});
    stalled.add({3000 * rb::ms, {}});
    require(stalled.frames.size() == 1);
    if (fixture) {
        for (auto& f : fight.frames) {
            const auto shade = static_cast<BYTE>((f.time / rb::ms) % 256);
            f = compress(wic, {64, 36}, {f.time, std::vector<unsigned char>(64 * 36 * 4, shade)});
        }
        save(fixture, fight);
    }
    std::cout << "PASS synthetic D3D11, JPEG, isolated pair, rapid follow-ups, hold and partial capture\n";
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
