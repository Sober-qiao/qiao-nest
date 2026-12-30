// mkicon.cpp - 生成“侨の小窝”应用图标（多尺寸 .ico）与预览图
// 图案：直接使用用户提供的原图（黑底白字手写“侨”，1024x1024，内嵌于 glyph_png.h），
// 不做任何旋转、加粗、裁剪、圆角、改色处理，仅按各输出尺寸等比缩放。
// 用 TDM-GCC + GDI+ 编译：g++ -std=c++14 -O2 -municode -DUNICODE -D_UNICODE mkicon.cpp -o mkicon.exe -lgdiplus -lole32 -lgdi32 -luuid
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <gdiplus.h>
#include <objidl.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "glyph_png.h"

using namespace Gdiplus;

// ============ 原图字形（tools/glyph.png → tools/glyph_png.h，逐字节内嵌，不做任何修改） ============
static IStream* g_glyphStream = NULL;
static Bitmap* g_glyph = NULL;

static bool LoadGlyph() {
    if (CreateStreamOnHGlobal(NULL, TRUE, &g_glyphStream) != S_OK) return false;
    ULONG wr = 0;
    g_glyphStream->Write(kGlyphPng, (ULONG)kGlyphPngSize, &wr);
    LARGE_INTEGER zero;
    zero.QuadPart = 0;
    g_glyphStream->Seek(zero, STREAM_SEEK_SET, NULL);
    g_glyph = Bitmap::FromStream(g_glyphStream, FALSE);
    return g_glyph != NULL && g_glyph->GetLastStatus() == Ok;
}

// 原图铺满 SxS 输出：不裁剪、不旋转、不改色、不加圆角或描边
static void RenderIcon(Graphics& g, float S) {
    if (!g_glyph) return;
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.DrawImage(g_glyph, RectF(0.0f, 0.0f, S, S));
}

// 将 Bitmap 存为 PNG 字节流
static bool BitmapToPng(Bitmap& bmp, std::vector<BYTE>& out) {
    CLSID clsid;
    if (CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}", &clsid) != S_OK) return false; // image/png
    IStream* st = NULL;
    if (CreateStreamOnHGlobal(NULL, TRUE, &st) != S_OK || !st) return false;
    bool ok = (bmp.Save(st, &clsid, NULL) == Ok);
    if (ok) {
        HGLOBAL hg = NULL;
        GetHGlobalFromStream(st, &hg);
        SIZE_T n = GlobalSize(hg);
        STATSTG ss;
        if (SUCCEEDED(st->Stat(&ss, STATFLAG_NONAME))) n = (SIZE_T)ss.cbSize.QuadPart;
        const BYTE* p = (const BYTE*)GlobalLock(hg);
        out.assign(p, p + n);
        GlobalUnlock(hg);
    }
    st->Release();
    return ok;
}

static void Put16(std::vector<BYTE>& v, WORD x) { v.push_back((BYTE)(x & 0xFF)); v.push_back((BYTE)(x >> 8)); }
static void Put32(std::vector<BYTE>& v, DWORD x) { for (int i = 0; i < 4; ++i) v.push_back((BYTE)((x >> (8 * i)) & 0xFF)); }

static std::vector<BYTE> MakeDib(Bitmap& bmp, int w, int h) {
    int maskRow = ((w + 31) / 32) * 4;
    std::vector<BYTE> v;
    Put32(v, 40);                 // biSize
    Put32(v, (DWORD)w);           // biWidth
    Put32(v, (DWORD)(h * 2));     // biHeight（含掩码）
    Put16(v, 1);                  // biPlanes
    Put16(v, 32);                 // biBitCount
    Put32(v, 0);                  // BI_RGB
    Put32(v, (DWORD)(h * (w * 4 + maskRow)));  // biSizeImage
    Put32(v, 0); Put32(v, 0); Put32(v, 0); Put32(v, 0);
    v.reserve(40 + h * (w * 4 + maskRow));
    // 像素：自下而上；BGRA 直通 alpha
    for (int y = h - 1; y >= 0; --y) {
        for (int x = 0; x < w; ++x) {
            Color c;
            bmp.GetPixel(x, y, &c);
            BYTE a = c.GetA();
            if (a == 0) { v.push_back(0); v.push_back(0); v.push_back(0); v.push_back(0); }
            else {
                BYTE r = c.GetR(), gg = c.GetG(), b = c.GetB();
                v.push_back(b); v.push_back(gg); v.push_back(r); v.push_back(a);
            }
        }
    }
    // AND 掩码：全透明处置 1
    for (int y = h - 1; y >= 0; --y) {
        std::vector<BYTE> row(maskRow, 0);
        for (int x = 0; x < w; ++x) {
            Color c;
            bmp.GetPixel(x, y, &c);
            if (c.GetA() == 0) row[x / 8] |= (BYTE)(0x80 >> (x % 8));
        }
        v.insert(v.end(), row.begin(), row.end());
    }
    return v;
}

static void RenderTo(Graphics& g, float S) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.SetCompositingQuality(CompositingQualityHighQuality);
    g.Clear(Color(0, 0, 0, 0));
    RenderIcon(g, S);
    g.Flush(FlushIntentionSync);
}

int wmain(int argc, wchar_t** argv) {
    GdiplusStartupInput gsi;
    ULONG_PTR token = 0;
    if (GdiplusStartup(&token, &gsi, NULL) != Ok) { fwprintf(stderr, L"gdiplus init failed\n"); return 1; }
    if (!LoadGlyph()) { fwprintf(stderr, L"glyph load failed\n"); GdiplusShutdown(token); return 1; }
    const wchar_t* outIco = (argc > 1) ? argv[1] : L"src/app.ico";
    const wchar_t* outPrev = (argc > 2) ? argv[2] : L"docs/icon_preview.png";
    const wchar_t* outPng256 = L"icon_256.png";
    // 模式：mkicon.exe logo <尺寸> <输出png> —— 输出透明底 PNG，用作软件侧栏的 Logo
    if (argc > 3 && wcscmp(argv[1], L"logo") == 0) {
        int s = _wtoi(argv[2]);
        if (s < 16) s = 16;
        {
            Bitmap bmp(s, s, PixelFormat32bppARGB);
            {
                Graphics g(&bmp);
                RenderTo(g, (float)s);
            }
            std::vector<BYTE> png;
            if (!BitmapToPng(bmp, png)) { GdiplusShutdown(token); return 1; }
            FILE* f = _wfopen(argv[3], L"wb");
            if (!f) { GdiplusShutdown(token); return 1; }
            fwrite(png.data(), 1, png.size(), f);
            fclose(f);
            fwprintf(stdout, L"wrote %ls (%dx%d, %d bytes)\n", argv[3], s, s, (int)png.size());
        }
        GdiplusShutdown(token);
        return 0;
    }

    // 可选：只输出某个尺寸的放大 PNG 供检查（argv[3] = 尺寸，argv[4] = 输出路径，argv[5] = 放大倍数）
    if (argc > 5) {
        int s = _wtoi(argv[3]);
        float zoom = (float)_wtof(argv[5]);
        {
        Bitmap bmp(s, s, PixelFormat32bppARGB);
        {
            Graphics g(&bmp);
            RenderTo(g, (float)s);
        }
        int z = (int)(s * zoom);
        Bitmap big(z, z, PixelFormat32bppARGB);
        {
            Graphics bg(&big);
            bg.SetInterpolationMode(InterpolationModeNearestNeighbor);
            bg.SetPixelOffsetMode(PixelOffsetModeHalf);
            bg.Clear(Color(255, 0x2A, 0x2F, 0x3E));
            bg.DrawImage(&bmp, Rect(0, 0, z, z));
            bg.Flush(FlushIntentionSync);
            std::vector<BYTE> png;
            if (BitmapToPng(big, png)) {
                FILE* f = _wfopen(argv[4], L"wb");
                if (f) { fwrite(png.data(), 1, png.size(), f); fclose(f); }
            }
        }
        }
        GdiplusShutdown(token);
        return 0;
    }

    const int sizes[] = { 16, 20, 24, 32, 40, 48, 64, 128, 256 };
    const int NS = sizeof(sizes) / sizeof(sizes[0]);
    struct Ent { int size; std::vector<BYTE> data; };
    std::vector<Ent> ents;
    std::vector<Bitmap*> keep;
    for (int i = 0; i < NS; ++i) {
        int s = sizes[i];
        Bitmap* bmp = new Bitmap(s, s, PixelFormat32bppARGB);
        {
            Graphics g(bmp);
            RenderTo(g, (float)s);
        }
        keep.push_back(bmp);
        Ent e;
        e.size = s;
        if (s >= 256) { if (!BitmapToPng(*bmp, e.data)) { fwprintf(stderr, L"png encode failed\n"); return 1; } }
        else e.data = MakeDib(*bmp, s, s);
        ents.push_back(e);
        if (s == 256) {
            std::vector<BYTE> png;
            if (BitmapToPng(*bmp, png)) { FILE* f = _wfopen(outPng256, L"wb"); if (f) { fwrite(png.data(), 1, png.size(), f); fclose(f); } }
        }
        fwprintf(stdout, L"rendered %dx%d (%s, %d bytes)\n", s, s, s >= 256 ? L"PNG" : L"DIB", (int)e.data.size());
    }

    // 写 ICO
    std::vector<BYTE> ico;
    Put16(ico, 0); Put16(ico, 1); Put16(ico, (WORD)NS);
    DWORD offset = 6 + 16 * NS;
    for (int i = 0; i < NS; ++i) {
        int s = ents[i].size;
        ico.push_back((BYTE)(s >= 256 ? 0 : s));
        ico.push_back((BYTE)(s >= 256 ? 0 : s));
        ico.push_back(0); ico.push_back(0);
        Put16(ico, 1); Put16(ico, 32);
        Put32(ico, (DWORD)ents[i].data.size());
        Put32(ico, offset);
        offset += (DWORD)ents[i].data.size();
    }
    for (int i = 0; i < NS; ++i) ico.insert(ico.end(), ents[i].data.begin(), ents[i].data.end());
    FILE* f = _wfopen(outIco, L"wb");
    if (!f) { fwprintf(stderr, L"cannot write %ls\n", outIco); return 1; }
    fwrite(ico.data(), 1, ico.size(), f);
    fclose(f);
    fwprintf(stdout, L"wrote %ls (%d bytes)\n", outIco, (int)ico.size());

    // 预览图：深 / 浅两种背景上的真实尺寸与放大对比
    {
        int PW = 1120, PH = 800;
        Bitmap prev(PW, PH, PixelFormat32bppARGB);
        Graphics pgr(&prev);
        pgr.SetSmoothingMode(SmoothingModeAntiAlias);
        pgr.SetPixelOffsetMode(PixelOffsetModeHalf);
        pgr.Clear(Color(255, 0xEE, 0xF1, 0xF7));
        SolidBrush dark(Color(255, 0x0E, 0x10, 0x16));
        pgr.FillRectangle(&dark, 0, 0, PW, 440);
        auto find = [&](int s) -> Bitmap* { for (size_t i = 0; i < keep.size(); ++i) if ((int)keep[i]->GetWidth() == s) return keep[i]; return NULL; };
        auto mk = [&](int s) -> Bitmap* {
            Bitmap* b = new Bitmap(s, s, PixelFormat32bppARGB);
            Graphics gg(b);
            RenderTo(gg, (float)s);
            return b;
        };
        auto zoomAt = [&](Bitmap* b, int x, int y, int z) {
            pgr.SetInterpolationMode(InterpolationModeNearestNeighbor);
            pgr.DrawImage(b, Rect(x, y, z, z));
            pgr.SetInterpolationMode(InterpolationModeDefault);
        };
        // 深底：真实尺寸 256/128/64/48/40/32/24/20/16
        int gs[9] = { 128, 64, 48, 40, 32, 24, 20, 16 };
        int gx = 28;
        for (int i = 0; i < 8; ++i) { pgr.DrawImage(find(gs[i]), gx, 28); gx += gs[i] + 14; }
        pgr.DrawImage(find(256), 836, 28);
        // 深底：放大检查（32→128, 24→96, 16→64, 48→96）
        zoomAt(find(32), 28, 200, 128);
        zoomAt(find(24), 172, 200, 96);
        zoomAt(find(20), 284, 200, 80);
        zoomAt(find(16), 380, 200, 64);
        zoomAt(find(48), 470, 200, 96);
        zoomAt(find(64), 582, 200, 96);
        // 浅底：真实尺寸
        int lx = 28;
        for (int i = 0; i < 8; ++i) { pgr.DrawImage(find(gs[i]), lx, 480); lx += gs[i] + 14; }
        pgr.DrawImage(find(256), 836, 470);
        // 浅底：放大检查
        zoomAt(find(32), 28, 640, 96);
        zoomAt(find(24), 140, 640, 72);
        zoomAt(find(16), 228, 640, 48);
        zoomAt(find(48), 292, 640, 72);
        zoomAt(find(64), 380, 640, 72);
        std::vector<BYTE> png;
        if (BitmapToPng(prev, png)) { FILE* pf = _wfopen(outPrev, L"wb"); if (pf) { fwrite(png.data(), 1, png.size(), pf); fclose(pf); } }
    }

    for (size_t i = 0; i < keep.size(); ++i) delete keep[i];
    delete g_glyph; g_glyph = NULL;
    if (g_glyphStream) { g_glyphStream->Release(); g_glyphStream = NULL; }
    GdiplusShutdown(token);
    return 0;
}
