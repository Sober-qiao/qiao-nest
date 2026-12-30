// mkicon.cpp - 生成“侨の小窝”应用图标（多尺寸 .ico）与预览图
// 图案：黑底圆角方形 + 白色手写体“侨”字（按手写原稿逐笔描摹成矢量笔画）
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
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace Gdiplus;

static const float PI = 3.14159265358979f;

static Color ColA(int a, unsigned rgb) {
    return Color((BYTE)a, (BYTE)((rgb >> 16) & 0xFF), (BYTE)((rgb >> 8) & 0xFF), (BYTE)(rgb & 0xFF));
}

static void RoundPath(GraphicsPath& p, float x, float y, float w, float h, float r) {
    if (r > w * 0.5f) r = w * 0.5f;
    if (r > h * 0.5f) r = h * 0.5f;
    float d = r * 2.0f;
    p.StartFigure();
    p.AddArc(x, y, d, d, 180.0f, 90.0f);
    p.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    p.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    p.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    p.CloseFigure();
}

// ============ 手写“侨”字笔画数据 ============
// 坐标为手写原稿照片上的像素位置（约 1220x1010 的取样区域），r 为该处笔锋半宽（像素）。
// 描摹时保留原稿的起笔顿点、行笔轻重、转折和钩挑，只把线条整体加粗到适合做图标的粗细。

struct Way { float x, y, r; };

struct Stroke {
    const Way* pts; int n;
};

// 1. 亻 顶部短撇（原稿写成带顿点的短横，左端有重顿）
static const Way kS1[] = {
    {432,180,22},{450,175,12},{488,180,8},{540,196,8},{600,217,8.5f},{660,229,8},{705,234,7.5f},{735,236,5.5f}
};
// 2. 右上长斜撇，末端小钩
static const Way kS2[] = {
    {717,68,3},{742,102,5.5f},{775,148,6},{815,202,6.5f},{860,262,7.5f},{910,322,8},{960,368,8},
    {1000,402,8},{1016,414,11.5f},{1028,414,10.5f},{1040,403,8},{1050,398,7},{1060,398,7.5f}
};
// 3. 右下一长斜，末端回钩带顿点
static const Way kS3[] = {
    {759,370,10},{778,386,7},{806,415,5.5f},{842,455,6},{880,500,6.5f},{920,548,6.5f},{960,590,6},{1000,630,6.5f},
    {1035,665,7},{1060,690,7.5f},{1076,703,10.5f},{1084,710,12.5f},{1086,700,10.5f},{1092,678,9},{1108,660,8},{1126,652,7},{1140,651,6.5f}
};
// 4. 乔 下部左撇（由右上起笔顿点向左下撇出，收笔渐细）
static const Way kS4[] = {
    {756,612,13},{752,645,9},{736,682,9},{712,718,9.5f},{682,752,10},{652,792,10},{626,838,10},{606,884,10},{592,925,8.5f},{580,960,5}
};
// 5. 乔 中部斜撇（从左上穿过竖画，落到右下）
static const Way kS5[] = {
    {610,332,3},{628,364,5.5f},{652,402,6},{685,445,6.5f},{718,488,6},{752,527,6.5f},{780,548,7},{797,563,8},
    {812,580,7},{836,587,6},{875,606,6.5f},{910,623,7},{938,633,7.5f},{948,636,5.5f}
};
// 6. 中竖（顶部与右斜共起笔成尖，行笔中段一次重按，底部向左下折收）
static const Way kS6[] = {
    {757,363,10},{760,392,8},{763,425,8.5f},{766,456,11},{774,487,8.5f},{784,518,7.5f},{795,548,8.5f},{804,578,8},
    {813,608,7.5f},{823,640,7.5f},{833,676,8},{842,712,8.5f},{850,748,8.5f},{856,780,8.5f},{861,806,10},{863,822,11},
    {856,838,11},{846,856,10.5f},{837,872,10},{833,882,8.5f}
};
// 7. 长横（自左向右微微上扬，右端收在顿点处）
static const Way kS7[] = {
    {66,696,4},{84,694,8.5f},{120,697,10},{170,700,10.5f},{230,696,10.5f},{300,689,10},{370,677,10.5f},{440,661,10},
    {510,647,10},{580,640,9.5f},{650,636,9},{710,632,9},{742,625,9},{755,614,11}
};
// 8. 中部短横（右端上挑成小钩）
static const Way kS8[] = {
    {440,494,3.5f},{466,505,7},{500,515,8},{540,523,8.5f},{585,531,8.5f},{620,535,9.5f},{644,531,10},{656,520,8},{659,510,4.5f}
};

static const Stroke kStrokes[] = {
    { kS1, (int)(sizeof(kS1) / sizeof(Way)) },
    { kS2, (int)(sizeof(kS2) / sizeof(Way)) },
    { kS3, (int)(sizeof(kS3) / sizeof(Way)) },
    { kS4, (int)(sizeof(kS4) / sizeof(Way)) },
    { kS5, (int)(sizeof(kS5) / sizeof(Way)) },
    { kS6, (int)(sizeof(kS6) / sizeof(Way)) },
    { kS7, (int)(sizeof(kS7) / sizeof(Way)) },
    { kS8, (int)(sizeof(kS8) / sizeof(Way)) },
};

// 手写稿坐标 → 图标设计坐标（1024x1024）
static const float GLYPH_SCALE = 0.76f;   // 原稿像素 → 设计单位
static const float GLYPH_CX = 607.0f;     // 原稿中字的中心
static const float GLYPH_CY = 514.0f;
static const float DESIGN = 1024.0f;

// 笔画半径：原稿细线 → 设计单位（整体收细：约 0.92 倍 + 6.0 单位），再按输出尺寸做小尺寸补偿
static float StrokeRadiusPx(float rCrop, float S, float add) {
    float rDes = rCrop * 0.92f + 6.0f + add;
    return rDes * (S / DESIGN);
}

// 小尺寸额外加粗量（设计单位）
static float SizeBoostAdd(int S) {
    if (S >= 64) return 0.0f;
    if (S >= 48) return 1.2f;
    if (S >= 40) return 2.4f;
    if (S >= 32) return 4.0f;
    if (S >= 24) return 6.5f;
    if (S >= 20) return 8.5f;
    return 12.0f;
}

// 一条笔画：沿 Catmull-Rom 样条密集落圆，合并成一个路径一次填充（变宽圆头笔触）
static void DrawBrushStroke(Graphics& g, const Stroke& st, float S, float add, unsigned rgb) {
    const float u = S / DESIGN;
    int n = st.n;
    GraphicsPath path;
    path.SetFillMode(FillModeWinding);
    for (int i = 0; i < n - 1; ++i) {
        const Way& w0 = st.pts[i > 0 ? i - 1 : i];
        const Way& w1 = st.pts[i];
        const Way& w2 = st.pts[i + 1];
        const Way& w3 = st.pts[i + 2 < n ? i + 2 : i + 1];
        float dx = w2.x - w1.x, dy = w2.y - w1.y;
        float len = std::sqrt(dx * dx + dy * dy);
        int steps = (int)(len / 1.6f);
        if (steps < 4) steps = 4;
        for (int k = 0; k <= steps; ++k) {
            if (k == steps && i < n - 2) continue;   // 段末点由下一段 k=0 补上，避免重复
            float t = (float)k / (float)steps;
            float t2 = t * t, t3 = t2 * t;
            auto cr = [&](float a, float b, float c, float d) {
                return 0.5f * ((2.0f * b) + (-a + c) * t + (2.0f * a - 5.0f * b + 4.0f * c - d) * t2 + (-a + 3.0f * b - 3.0f * c + d) * t3);
            };
            float x = cr(w0.x, w1.x, w2.x, w3.x);
            float y = cr(w0.y, w1.y, w2.y, w3.y);
            float r = cr(w0.r, w1.r, w2.r, w3.r);
            if (r < 1.2f) r = 1.2f;
            float px = (512.0f + (x - GLYPH_CX) * GLYPH_SCALE) * u;
            float py = (512.0f + (y - GLYPH_CY) * GLYPH_SCALE) * u;
            float pr = StrokeRadiusPx(r, S, add);
            path.AddEllipse(px - pr, py - pr, pr * 2.0f, pr * 2.0f);
        }
    }
    SolidBrush br(ColA(255, rgb));
    g.FillPath(&br, &path);
}

// 黑色圆角底 + 白色手写“侨”
static void RenderIcon(Graphics& g, float S) {
    int sInt = (int)(S + 0.5f);
    float add = SizeBoostAdd(sInt);

    float margin = 0.028f * S;
    float rad = 0.228f * S;
    float x = margin, y = margin, w = S - 2.0f * margin, h = S - 2.0f * margin;

    GraphicsPath tile;
    RoundPath(tile, x, y, w, h, rad);

    // 黑底：左上略亮的炭黑 → 右下纯黑，保持“黑底”观感又有一点立体感
    {
        LinearGradientBrush bg(PointF(x, y), PointF(x + w, y + h), ColA(255, 0x17191F), ColA(255, 0x000000));
        bg.SetWrapMode(WrapModeClamp);
        Color stops[3] = { ColA(255, 0x191B22), ColA(255, 0x0A0B0E), ColA(255, 0x000000) };
        REAL pos[3] = { 0.0f, 0.48f, 1.0f };
        bg.SetInterpolationColors(stops, pos, 3);
        g.FillPath(&bg, &tile);
    }

    // 字：纯白手写笔画（整体绕图标中心逆时针旋转 90°）
    GraphicsState st = g.Save();
    g.TranslateTransform(S * 0.5f, S * 0.5f);
    g.RotateTransform(-90.0f);
    g.TranslateTransform(-S * 0.5f, -S * 0.5f);
    g.SetClip(&tile);
    for (size_t i = 0; i < sizeof(kStrokes) / sizeof(kStrokes[0]); ++i) {
        DrawBrushStroke(g, kStrokes[i], S, add, 0xFFFFFF);
    }
    g.Restore(st);

    // 细边高光：在深色任务栏 / 深色桌面上也能看清圆角轮廓
    {
        float m2 = margin + 0.6f;
        GraphicsPath rim;
        RoundPath(rim, m2, m2, S - 2 * m2, S - 2 * m2, std::max(1.0f, rad - 0.6f));
        LinearGradientBrush rb(PointF(0, 0), PointF(S, S), ColA(60, 0xFFFFFF), ColA(16, 0xFFFFFF));
        Color stops[3] = { ColA(64, 0xFFFFFF), ColA(28, 0xFFFFFF), ColA(14, 0xFFFFFF) };
        REAL pos[3] = { 0.0f, 0.45f, 1.0f };
        rb.SetInterpolationColors(stops, pos, 3);
        Pen pen(&rb, std::max(1.0f, 0.012f * S));
        g.DrawPath(&pen, &rim);
    }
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
    GdiplusShutdown(token);
    return 0;
}
