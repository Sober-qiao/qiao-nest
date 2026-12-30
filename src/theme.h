// theme.h - 配色、字体与 GDI+ 绘图辅助
#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <cmath>
#include "util.h"

namespace ui {

using Gdiplus::Graphics;
using Gdiplus::RectF;
using Gdiplus::PointF;
using Gdiplus::Color;
using Gdiplus::SolidBrush;
using Gdiplus::Pen;
using Gdiplus::Font;
using Gdiplus::FontFamily;
using Gdiplus::FontStyle;
using Gdiplus::FontStyleRegular;
using Gdiplus::FontStyleBold;
using Gdiplus::UnitPixel;
using Gdiplus::StringFormat;
using Gdiplus::StringAlignment;
using Gdiplus::StringAlignmentNear;
using Gdiplus::StringAlignmentCenter;
using Gdiplus::StringAlignmentFar;
using Gdiplus::StringFormatFlagsNoWrap;
using Gdiplus::StringFormatFlagsMeasureTrailingSpaces;
using Gdiplus::StringFormatFlagsLineLimit;
using Gdiplus::StringTrimming;
using Gdiplus::StringTrimmingNone;
using Gdiplus::StringTrimmingEllipsisCharacter;
using Gdiplus::GraphicsPath;
using Gdiplus::LinearGradientBrush;
using Gdiplus::LinearGradientMode;
using Gdiplus::LinearGradientModeVertical;
using Gdiplus::LinearGradientModeHorizontal;
using Gdiplus::LinearGradientModeForwardDiagonal;
using Gdiplus::Point;
using Gdiplus::SizeF;
using Gdiplus::SmoothingModeAntiAlias;
using Gdiplus::SmoothingModeNone;
using Gdiplus::TextRenderingHintClearTypeGridFit;
using Gdiplus::TextRenderingHintAntiAlias;
using Gdiplus::DashStyleSolid;
using Gdiplus::LineCapRound;
using Gdiplus::LineJoinRound;

inline Color C(unsigned rgb, int a = 255) {
    if (a < 0) a = 0;
    if (a > 255) a = 255;
    return Color((::BYTE)a, (::BYTE)((rgb >> 16) & 0xFF), (::BYTE)((rgb >> 8) & 0xFF), (::BYTE)(rgb & 0xFF));
}

// ---------------- 基础色（黑白主题：纸白 / 墨黑 / 灰阶） ----------------
const unsigned COL_BG        = 0xF2F2F2;
const unsigned COL_SURFACE   = 0xFFFFFF;
const unsigned COL_SIDE1     = 0x0B0B0B;
const unsigned COL_SIDE2     = 0x1E1E1E;
const unsigned COL_INK       = 0x121212;
const unsigned COL_INK2      = 0x454545;
const unsigned COL_MUTED     = 0x8A8A8A;
const unsigned COL_BORDER    = 0xE2E2E2;
const unsigned COL_SOFT      = 0xEDEDED;
const unsigned COL_SOFT2     = 0xF6F6F6;
const unsigned COL_GREEN     = 0x101010;
const unsigned COL_GREEN_BG  = 0xE9E9E9;
const unsigned COL_RED       = 0x5C5C5C;
const unsigned COL_RED_BG    = 0xD6D6D6;
const unsigned COL_AMBER     = 0x5E5E5E;
const unsigned COL_AMBER_BG  = 0xE9E9E9;
const unsigned COL_PURPLE    = 0x333333;
const unsigned COL_PURPLE_BG = 0xE2E2E2;
const unsigned COL_BLUE_BG   = 0xE9E9E9;
const unsigned COL_TEAL      = 0x666666;
const unsigned COL_TEAL_BG   = 0xEDEDED;

struct AccentDef {
    unsigned main;
    unsigned second;
    unsigned soft;
    unsigned dark;
    const wchar_t* name;
};

inline const AccentDef& AccentAt(int idx) {
    static const AccentDef defs[4] = {
        { 0x161616, 0x3C3C3C, 0xECECEC, 0x000000, L"墨黑" },
        { 0x2F2F2F, 0x545454, 0xE8E8E8, 0x151515, L"炭灰" },
        { 0x484848, 0x6B6B6B, 0xE6E6E6, 0x2E2E2E, L"铅灰" },
        { 0x626262, 0x838383, 0xE9E9E9, 0x484848, L"银灰" }
    };
    return defs[(idx < 0 || idx > 3) ? 0 : idx];
}

// ---------------- 字体 ----------------
struct Fonts {
    FontFamily* family;
    Font* hero;    // 27 bold
    Font* h2;      // 21 bold
    Font* h3;      // 17 bold
    Font* h4;      // 14.5 bold
    Font* body;    // 14
    Font* bodyL;   // 15.5
    Font* small;   // 12.5
    Font* smallB;  // 12.5 bold
    Font* tiny;    // 11.5
    Font* tinyB;   // 11.5 bold
    Font* num;     // 26 bold
    Font* numXL;   // 36 bold
    Font* note;    // 15

    Fonts() : family(NULL) {}
    ~Fonts() { Free(); }

    void Init() {
        const wchar_t* names[3] = { L"Microsoft YaHei UI", L"Microsoft YaHei", L"SimHei" };
        for (int i = 0; i < 3; ++i) {
            FontFamily* f = new FontFamily(names[i]);
            if (f->GetLastStatus() == Gdiplus::Ok) { family = f; break; }
            delete f;
        }
        if (!family) family = new FontFamily(L"SimSun");
        hero   = new Font(family, 27.0f, FontStyleBold, UnitPixel);
        h2     = new Font(family, 21.0f, FontStyleBold, UnitPixel);
        h3     = new Font(family, 17.0f, FontStyleBold, UnitPixel);
        h4     = new Font(family, 14.5f, FontStyleBold, UnitPixel);
        body   = new Font(family, 14.0f, FontStyleRegular, UnitPixel);
        bodyL  = new Font(family, 15.5f, FontStyleRegular, UnitPixel);
        small  = new Font(family, 12.5f, FontStyleRegular, UnitPixel);
        smallB = new Font(family, 12.5f, FontStyleBold, UnitPixel);
        tiny   = new Font(family, 11.5f, FontStyleRegular, UnitPixel);
        tinyB  = new Font(family, 11.5f, FontStyleBold, UnitPixel);
        num    = new Font(family, 26.0f, FontStyleBold, UnitPixel);
        numXL  = new Font(family, 36.0f, FontStyleBold, UnitPixel);
        note   = new Font(family, 15.0f, FontStyleRegular, UnitPixel);
    }

    void Free() {
        delete hero; delete h2; delete h3; delete h4; delete body; delete bodyL;
        delete small; delete smallB; delete tiny; delete tinyB; delete num; delete numXL; delete note;
        delete family;
        hero = NULL; h2 = NULL; h3 = NULL; h4 = NULL; body = NULL; bodyL = NULL;
        small = NULL; smallB = NULL; tiny = NULL; tinyB = NULL; num = NULL; numXL = NULL; note = NULL;
        family = NULL;
    }
};

// ---------------- 交互热区 ----------------
struct Hit {
    float x, y, w, h;
    int id;
    int data;
    bool contains(float px, float py) const {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
};

// ---------------- 绘图辅助 ----------------
inline void RoundPath(GraphicsPath& path, const RectF& r, float rad) {
    float d = rad * 2.0f;
    if (d > r.Width) d = r.Width;
    if (d > r.Height) d = r.Height;
    if (d < 0.1f) { path.AddRectangle(r); return; }
    path.AddArc(r.X, r.Y, d, d, 180.0f, 90.0f);
    path.AddArc(r.X + r.Width - d, r.Y, d, d, 270.0f, 90.0f);
    path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0.0f, 90.0f);
    path.AddArc(r.X, r.Y + r.Height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

inline void FillRound(Graphics& g, const RectF& r, float rad, const Color& c) {
    GraphicsPath p;
    RoundPath(p, r, rad);
    SolidBrush b(c);
    g.FillPath(&b, &p);
}

inline void FillRound(Graphics& g, const RectF& r, float rad, unsigned rgb, int alpha = 255) {
    FillRound(g, r, rad, C(rgb, alpha));
}

inline void StrokeRound(Graphics& g, const RectF& r, float rad, unsigned rgb, int alpha = 255, float w = 1.0f) {
    GraphicsPath p;
    RoundPath(p, r, rad);
    Pen pen(C(rgb, alpha), w);
    g.DrawPath(&pen, &p);
}

inline void StrokeRoundC(Graphics& g, const RectF& r, float rad, const Color& c, float w = 1.0f) {
    GraphicsPath p;
    RoundPath(p, r, rad);
    Pen pen(c, w);
    g.DrawPath(&pen, &p);
}

inline void GradRound(Graphics& g, const RectF& r, float rad, unsigned rgb1, unsigned rgb2, float angleDeg = 0.0f, int a1 = 255, int a2 = 255) {
    GraphicsPath p;
    RoundPath(p, r, rad);
    float ra = angleDeg * 3.14159265f / 180.0f;
    float cx = r.X + r.Width * 0.5f;
    float cy = r.Y + r.Height * 0.5f;
    float half = (std::fabs(r.Width * std::cos(ra)) + std::fabs(r.Height * std::sin(ra))) * 0.5f;
    PointF p1(cx - std::cos(ra) * half, cy - std::sin(ra) * half);
    PointF p2(cx + std::cos(ra) * half, cy + std::sin(ra) * half);
    LinearGradientBrush br(p1, p2, C(rgb1, a1), C(rgb2, a2));
    g.FillPath(&br, &p);
}

inline void GradRect(Graphics& g, const RectF& r, unsigned rgb1, unsigned rgb2, float angleDeg = 90.0f, int a1 = 255, int a2 = 255) {
    float ra = angleDeg * 3.14159265f / 180.0f;
    float cx = r.X + r.Width * 0.5f;
    float cy = r.Y + r.Height * 0.5f;
    float half = (std::fabs(r.Width * std::cos(ra)) + std::fabs(r.Height * std::sin(ra))) * 0.5f;
    PointF p1(cx - std::cos(ra) * half, cy - std::sin(ra) * half);
    PointF p2(cx + std::cos(ra) * half, cy + std::sin(ra) * half);
    LinearGradientBrush br(p1, p2, C(rgb1, a1), C(rgb2, a2));
    g.FillRectangle(&br, r);
}

// 柔和卡片阴影（多层低透明度圆角）
inline void Shadow(Graphics& g, const RectF& r, float rad, int strength = 1) {
    for (int i = 3; i >= 1; --i) {
        RectF rr(r.X - i * 0.8f, r.Y + i * 1.2f + 1.0f, r.Width + i * 1.6f, r.Height + i * 1.2f);
        FillRound(g, rr, rad + i, 0x000000, 5 * strength);
    }
}

// 单行 / 换行文本。align: 0 左 1 中 2 右；valign: 0 上 1 中 2 下
inline void DrawTxt(Graphics& g, const std::wstring& s, Font* f, unsigned rgb, RectF r, int align = 0, int valign = 0, bool wrap = false, bool ellipsis = false, int alpha = 255) {
    if (s.empty()) return;
    StringFormat sf;
    sf.SetAlignment(align == 0 ? StringAlignmentNear : (align == 1 ? StringAlignmentCenter : StringAlignmentFar));
    sf.SetLineAlignment(valign == 0 ? StringAlignmentNear : (valign == 1 ? StringAlignmentCenter : StringAlignmentFar));
    float pad = f->GetSize() / 6.0f;
    if (!wrap) {
        sf.SetFormatFlags(StringFormatFlagsNoWrap);
        sf.SetTrimming(ellipsis ? StringTrimmingEllipsisCharacter : StringTrimmingNone);
        if (ellipsis) r.Width += pad * 2.0f;
    } else {
        sf.SetTrimming(StringTrimmingNone);
    }
    if (align == 0) r.X -= pad;
    if (valign == 0) r.Y -= pad;
    SolidBrush br(C(rgb, alpha));
    g.DrawString(s.c_str(), (INT)s.size(), f, r, &sf, &br);
}

inline void DrawTxtC(Graphics& g, const std::wstring& s, Font* f, const Color& c, RectF r, int align = 0, int valign = 0, bool wrap = false, bool ellipsis = false) {
    if (s.empty()) return;
    StringFormat sf;
    sf.SetAlignment(align == 0 ? StringAlignmentNear : (align == 1 ? StringAlignmentCenter : StringAlignmentFar));
    sf.SetLineAlignment(valign == 0 ? StringAlignmentNear : (valign == 1 ? StringAlignmentCenter : StringAlignmentFar));
    float pad = f->GetSize() / 6.0f;
    if (!wrap) {
        sf.SetFormatFlags(StringFormatFlagsNoWrap);
        sf.SetTrimming(ellipsis ? StringTrimmingEllipsisCharacter : StringTrimmingNone);
        if (ellipsis) r.Width += pad * 2.0f;
    } else {
        sf.SetTrimming(StringTrimmingNone);
    }
    if (align == 0) r.X -= pad;
    if (valign == 0) r.Y -= pad;
    SolidBrush br(c);
    g.DrawString(s.c_str(), (INT)s.size(), f, r, &sf, &br);
}

// 测量换行文本高度
inline float MeasureTxtH(Graphics& g, const std::wstring& s, Font* f, float w) {
    if (s.empty()) return 0.0f;
    if (w < 10.0f) w = 10.0f;
    StringFormat sf;
    RectF layout(0, 0, w, 100000.0f);
    RectF bound;
    g.MeasureString(s.c_str(), (INT)s.size(), f, layout, &sf, &bound);
    return bound.Height;
}

// 测量单行文本宽度
inline float MeasureTxtW(Graphics& g, const std::wstring& s, Font* f) {
    if (s.empty()) return 0.0f;
    StringFormat sf;
    sf.SetFormatFlags(StringFormatFlagsNoWrap | StringFormatFlagsMeasureTrailingSpaces);
    RectF layout(0, 0, 8000.0f, 200.0f);
    RectF bound;
    g.MeasureString(s.c_str(), (INT)s.size(), f, layout, &sf, &bound);
    float w = bound.Width - f->GetSize() / 3.0f;
    return w < 0 ? 0 : w;
}

// 进度条
inline void ProgressBar(Graphics& g, const RectF& r, float pct, unsigned fill, unsigned track = COL_SOFT, int trackAlpha = 255) {
    float rad = r.Height / 2.0f;
    FillRound(g, r, rad, C(track, trackAlpha));
    if (pct < 0) pct = 0;
    if (pct > 1) pct = 1;
    float w = r.Width * pct;
    if (w < 0.5f) return;
    if (w < r.Height) w = r.Height;
    if (w > r.Width) w = r.Width;
    RectF fr(r.X, r.Y, w, r.Height);
    FillRound(g, fr, rad, C(fill));
}

inline void DrawLine(Graphics& g, float x1, float y1, float x2, float y2, unsigned rgb, int alpha = 255, float w = 1.0f) {
    Pen pen(C(rgb, alpha), w);
    g.DrawLine(&pen, x1, y1, x2, y2);
}

inline void FillCircle(Graphics& g, float cx, float cy, float r, unsigned rgb, int alpha = 255) {
    SolidBrush b(C(rgb, alpha));
    g.FillEllipse(&b, cx - r, cy - r, r * 2, r * 2);
}

inline void StrokeCircle(Graphics& g, float cx, float cy, float r, unsigned rgb, int alpha = 255, float w = 1.0f) {
    Pen pen(C(rgb, alpha), w);
    g.DrawEllipse(&pen, cx - r, cy - r, r * 2, r * 2);
}

inline void DrawCheck(Graphics& g, float cx, float cy, float s, unsigned rgb, int alpha = 255, float w = 2.0f) {
    Pen pen(C(rgb, alpha), w);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    Gdiplus::PointF pts[3];
    pts[0] = PointF(cx - s * 0.55f, cy + s * 0.02f);
    pts[1] = PointF(cx - s * 0.12f, cy + s * 0.42f);
    pts[2] = PointF(cx + s * 0.60f, cy - s * 0.40f);
    g.DrawLines(&pen, pts, 3);
}

inline void DrawCross(Graphics& g, float cx, float cy, float s, unsigned rgb, int alpha = 255, float w = 2.0f) {
    Pen pen(C(rgb, alpha), w);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&pen, cx - s * 0.5f, cy - s * 0.5f, cx + s * 0.5f, cy + s * 0.5f);
    g.DrawLine(&pen, cx + s * 0.5f, cy - s * 0.5f, cx - s * 0.5f, cy + s * 0.5f);
}

} // namespace ui
