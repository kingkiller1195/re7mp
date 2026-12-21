#include "banner_art_win.hpp"

#include <windows.h>
#include <wincodec.h>

#include <string>

namespace re7mp {

namespace fs = std::filesystem;

fs::path find_library_hero(const fs::path& steam_root, uint32_t app_id) {
    std::error_code ec;
    const fs::path dir = steam_root / L"appcache" / L"librarycache" / std::to_wstring(app_id);
    if (fs::exists(dir / L"library_hero.jpg", ec)) return dir / L"library_hero.jpg";
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (it->is_directory(e2) && fs::exists(it->path() / L"library_hero.jpg", e2)) return it->path() / L"library_hero.jpg";
    }
    return {};
}

BannerArt load_banner_art(const fs::path& file) {
    BannerArt art;
    IWICImagingFactory* factory = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* conv = nullptr;
    UINT w = 0, h = 0;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->CreateDecoderFromFilename(file.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&conv)) &&
        SUCCEEDED(conv->Initialize(frame, GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(conv->GetSize(&w, &h)) && w >= 64 && h >= 32 && w <= 8192 && h <= 8192) {
        art.px.resize(static_cast<size_t>(w) * h);
        if (SUCCEEDED(conv->CopyPixels(nullptr, w * 4, static_cast<UINT>(art.px.size() * 4), reinterpret_cast<BYTE*>(art.px.data())))) {
            art.w = static_cast<int>(w), art.h = static_cast<int>(h);
        } else {
            art.px.clear();
        }
    }
    if (conv) conv->Release();
    if (frame) frame->Release();
    if (decoder) decoder->Release();
    if (factory) factory->Release();
    return art;
}

}  // namespace re7mp
