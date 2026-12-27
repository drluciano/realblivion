// Offline pixel measurements for the 960 x 540 HUD in R10. No game or capture APIs.
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using Gdiplus::Bitmap;
using Gdiplus::Color;

struct Sample {
    int marker;  // 0 unknown, 1 white, 2 red
    int fill;    // -1 when the target panel cannot be identified
};

Sample measure(Bitmap& image) {
    if (image.GetLastStatus() != Gdiplus::Ok || image.GetWidth() != 960 || image.GetHeight() != 540)
        throw std::runtime_error("Expected a readable 960 x 540 image.");
    auto pixel = [&](int x, int y) {
        Color c;
        if (image.GetPixel(x, y, &c) != Gdiplus::Ok)
            throw std::runtime_error("Cannot read image pixels.");
        return c;
    };

    // Require all four diagonal strokes. The center dot and sneak eye can coexist.
    bool white = true, red = true;
    for (int sx : {-1, 1}) for (int sy : {-1, 1}) {
        int light = 0, lightPeak = 0, warm = 0, warmPeak = 0;
        for (int d = 7; d <= 16; ++d) for (int offset = -1; offset <= 1; ++offset) {
            const auto c = pixel(480 - (sx > 0) + sx * d, 270 - (sy > 0) + sy * (d + offset));
            const int value = std::min(c.GetR(), c.GetG());
            const int delta = c.GetR() - c.GetG();
            light += value > 85;
            lightPeak = std::max(lightPeak, value);
            warm += delta > 50 && c.GetR() > 80;
            warmPeak = std::max(warmPeak, delta);
        }
        white = white && light >= 10 && lightPeak >= 200;
        red = red && warm >= 8 && warmPeak >= 100;
    }

    // Gate the red strip on the top and bottom borders and visible name text.
    int border = 0, fill = 0, label = 0;
    for (int x = 405; x < 555; ++x) {
        const auto top = pixel(x, 67), bar = pixel(x, 72), bottom = pixel(x, 76);
        border += top.GetR() > 85 && bottom.GetR() > 95 &&
                  top.GetR() > bar.GetR() - 12 && bottom.GetR() > bar.GetR() - 5;
        fill += bar.GetR() - bar.GetG() > 40;
    }
    for (int y = 89; y < 101; ++y) for (int x = 461; x < 499; ++x) {
        const auto c = pixel(x, y);
        label += c.GetR() > 150 && c.GetG() > 125 && c.GetB() > 90;
    }
    return {white == red ? 0 : white ? 1 : 2, border >= 120 && label >= 60 ? fill : -1};
}

bool selfTest() {
    Bitmap image(960, 540, PixelFormat32bppARGB);
    const Color ivory(245, 230, 218), crimson(190, 20, 20);
    for (int x = 450; x < 510; ++x) image.SetPixel(x, 270, ivory);
    if (measure(image).marker || measure(image).fill != -1) return false;
    for (int x = 405; x < 555; ++x) {
        image.SetPixel(x, 67, ivory);
        image.SetPixel(x, 76, ivory);
        if (x >= 460 && x < 500) image.SetPixel(x, 72, crimson);
    }
    if (measure(image).fill != -1) return false;
    for (int x = 461; x < 499; ++x) for (int y : {90, 91}) image.SetPixel(x, y, ivory);
    if (measure(image).fill != 40) return false;
    for (int expected : {1, 2}) {
        for (int sx : {-1, 1}) for (int sy : {-1, 1}) {
            if (sx == 1 && sy == 1 && measure(image).marker) return false;
            for (int d = 7; d <= 16; ++d)
                image.SetPixel(480 - (sx > 0) + sx * d, 270 - (sy > 0) + sy * d,
                               expected == 1 ? ivory : crimson);
        }
        if (measure(image).marker != expected) return false;
    }
    Bitmap wrong(480, 270, PixelFormat32bppARGB);
    try { measure(wrong); } catch (const std::runtime_error&) { return true; }
    return false;
}

int run(int argc, wchar_t** argv) {
    if (argc == 2 && std::wstring(argv[1]) == L"--self-test") return selfTest() ? 0 : 1;
    if (argc != 3) throw std::runtime_error("Expected a trial folder and frame count.");
    const int count = std::stoi(argv[2]);
    if (count < 1 || count > 2100) throw std::runtime_error("Invalid frame count.");
    for (int i = 0; i < count; ++i) {
        const auto path = std::filesystem::path(argv[1]) / (std::to_wstring(i) + L".jpg");
        Bitmap image(path.c_str());
        const auto sample = measure(image);
        std::cout << i << ',' << sample.marker << ',' << sample.fill << '\n';
    }
    return 0;
}
}

int wmain(int argc, wchar_t** argv) {
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token{};
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) return 1;
    int result = 1;
    try { result = run(argc, argv); }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; }
    Gdiplus::GdiplusShutdown(token);
    return result;
}
