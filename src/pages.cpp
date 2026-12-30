// pages.cpp - 全部页面绘制（GDI+ 自绘）
#include "app.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace ui;

// SIDEBAR_W 定义在 app.h（绘制与动画局部重绘共用）
static const float CONTENT_L = 248.0f;
static const float CONTENT_R = 24.0f;
static const float CONTENT_T = 88.0f;

static std::wstring Pct(int a, int b) {
    if (b <= 0) return L"—";
    int p = (int)(a * 100.0f / b + 0.5f);
    return std::to_wstring(p) + L"%";
}

static std::wstring OneLine(const std::wstring& s) {
    std::wstring o;
    o.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        wchar_t c = s[i];
        if (c == L'\n' || c == L'\r' || c == L'\t') {
            if (!o.empty() && o[o.size() - 1] != L' ') o += L' ';
        } else {
            o += c;
        }
    }
    return o;
}

// ================= 通用小组件 =================

void App::DrawIcon(Graphics& g, int kind, RectF r, unsigned rgb, float sw, int alpha) {
    float x = r.X, y = r.Y, w = r.Width, h = r.Height;
    Pen pen(C(rgb, alpha), sw);
    pen.SetStartCap(LineCapRound);
    pen.SetEndCap(LineCapRound);
    pen.SetLineJoin(LineJoinRound);
    SolidBrush br(C(rgb, alpha));
    switch (kind) {
        case 0: { // 总览：四宫格
            float s = w * 0.36f, gap = w * 0.12f, x0 = x + w * 0.08f, y0 = y + h * 0.08f;
            FillRound(g, RectF(x0, y0, s, s), 2.5f, C(rgb, alpha));
            FillRound(g, RectF(x0 + s + gap, y0, s, s), 2.5f, C(rgb, alpha));
            FillRound(g, RectF(x0, y0 + s + gap, s, s), 2.5f, C(rgb, alpha));
            FillRound(g, RectF(x0 + s + gap, y0 + s + gap, s, s), 2.5f, C(rgb, alpha));
            break;
        }
        case 1: { // 刷题：文档
            GraphicsPath p;
            RoundPath(p, RectF(x + w * 0.17f, y + h * 0.08f, w * 0.66f, h * 0.84f), 3.0f);
            g.DrawPath(&pen, &p);
            g.DrawLine(&pen, x + w * 0.32f, y + h * 0.34f, x + w * 0.68f, y + h * 0.34f);
            g.DrawLine(&pen, x + w * 0.32f, y + h * 0.56f, x + w * 0.54f, y + h * 0.56f);
            break;
        }
        case 2: { // 错题：圆圈 + 叉
            g.DrawEllipse(&pen, x + w * 0.10f, y + h * 0.10f, w * 0.80f, h * 0.80f);
            g.DrawLine(&pen, x + w * 0.34f, y + h * 0.34f, x + w * 0.66f, y + h * 0.66f);
            g.DrawLine(&pen, x + w * 0.66f, y + h * 0.34f, x + w * 0.34f, y + h * 0.66f);
            break;
        }
        case 3: { // 笔记：铅笔
            g.DrawLine(&pen, x + w * 0.24f, y + h * 0.76f, x + w * 0.76f, y + h * 0.24f);
            g.DrawLine(&pen, x + w * 0.24f, y + h * 0.76f, x + w * 0.18f, y + h * 0.82f);
            g.DrawLine(&pen, x + w * 0.64f, y + h * 0.24f, x + w * 0.76f, y + h * 0.36f);
            break;
        }
        case 4: { // 统计：柱状
            float bw = w * 0.17f, gap = w * 0.11f, x0 = x + w * 0.13f;
            float hs[3] = { 0.40f, 0.64f, 0.88f };
            for (int i = 0; i < 3; ++i) {
                float bh = h * hs[i];
                FillRound(g, RectF(x0 + i * (bw + gap), y + h - bh, bw, bh), 2.0f, C(rgb, alpha));
            }
            break;
        }
        case 5: { // 设置：滑杆
            float xs[3] = { 0.64f, 0.36f, 0.70f };
            for (int i = 0; i < 3; ++i) {
                float ly = y + h * (0.20f + i * 0.30f);
                g.DrawLine(&pen, x + w * 0.10f, ly, x + w * 0.90f, ly);
                float kx = x + w * xs[i];
                g.FillEllipse(&br, kx - 2.8f, ly - 2.8f, 5.6f, 5.6f);
            }
            break;
        }
        case 6: { // 搜索
            g.DrawEllipse(&pen, x + w * 0.12f, y + h * 0.10f, w * 0.54f, h * 0.54f);
            g.DrawLine(&pen, x + w * 0.60f, y + h * 0.58f, x + w * 0.88f, y + h * 0.88f);
            break;
        }
        case 7: { // 锁
            GraphicsPath p;
            RoundPath(p, RectF(x + w * 0.18f, y + h * 0.44f, w * 0.64f, h * 0.46f), 3.0f);
            g.DrawPath(&pen, &p);
            g.DrawArc(&pen, x + w * 0.30f, y + h * 0.12f, w * 0.40f, h * 0.52f, 180.0f, 180.0f);
            g.FillEllipse(&br, x + w * 0.455f, y + h * 0.60f, w * 0.09f, h * 0.13f);
            break;
        }
        default: break;
    }
}

float App::ChipW(Graphics& g, const std::wstring& text) {
    return MeasureTxtW(g, text, fonts.small) + 30.0f;
}

void App::DrawChip(Graphics& g, float x, float y, const std::wstring& text, bool active, int id, int data, bool onCard) {
    float w = ChipW(g, text), h = 30.0f;
    RectF r(x, y, w, h);
    bool hot = Hot(id, data);
    if (active) {
        FillRound(g, r, 15.0f, C(hot ? accentDark : accent));
        DrawTxt(g, text, fonts.smallB, 0xFFFFFF, r, 1, 1);
    } else {
        FillRound(g, r, 15.0f, C(hot ? accentSoft : (onCard ? 0xF0F0F0u : 0xFFFFFFu)));
        DrawTxt(g, text, fonts.small, hot ? accent : COL_INK2, r, 1, 1);
    }
    AddHit(r, id, data);
}

void App::DrawButton(Graphics& g, RectF r, const std::wstring& text, int style, int id, int data, bool enabled) {
    bool hot = enabled && Hot(id, data);
    Font* f = (r.Height <= 36.0f) ? fonts.smallB : fonts.h4;
    float rad = 10.0f;
    if (r.Height < 32.0f) rad = 8.0f;
    switch (style) {
        case 0:
            FillRound(g, r, rad, enabled ? C(hot ? accentDark : accent) : C(0xC9C9C9u));
            DrawTxt(g, text, f, 0xFFFFFF, r, 1, 1, false, false, enabled ? 255 : 220);
            break;
        case 1:
            FillRound(g, r, rad, C(hot ? COL_SOFT : 0xFFFFFFu));
            StrokeRound(g, r, rad, enabled ? (hot ? accent : COL_BORDER) : COL_BORDER, enabled ? 255 : 140, 1.0f);
            DrawTxt(g, text, f, enabled ? (hot ? accent : COL_INK2) : 0xBDBDBDu, r, 1, 1);
            break;
        case 2:
            FillRound(g, r, rad, C(hot ? 0x333333 : COL_GREEN));
            DrawTxt(g, text, f, 0xFFFFFF, r, 1, 1);
            break;
        case 3:
            FillRound(g, r, rad, C(hot ? 0xC9C9C9 : COL_RED_BG));
            DrawTxt(g, text, f, COL_RED, r, 1, 1);
            break;
        case 4:
            FillRound(g, r, rad, C(hot ? 0xEDEDED : 0xFFFFFFu));
            DrawTxt(g, text, f, accentDark, r, 1, 1);
            break;
        case 5:
            FillRound(g, r, rad, C(hot ? 0xD4D4D4 : COL_GREEN_BG));
            DrawTxt(g, text, f, 0x1C1C1C, r, 1, 1);
            break;
        case 6:
            if (hot) FillRound(g, r, rad, C(COL_RED_BG));
            DrawTxt(g, text, f, COL_RED, r, 1, 1);
            break;
        default: break;
    }
    if (enabled && id != ACT_NONE) AddHit(r, id, data);
}

void App::DrawTag(Graphics& g, float x, float y, const std::wstring& text, unsigned fg, unsigned bg, float* outW) {
    float w = MeasureTxtW(g, text, fonts.tiny) + 18.0f;
    if (w < 34.0f) w = 34.0f;
    RectF r(x, y, w, 24.0f);
    FillRound(g, r, 6.0f, C(bg));
    DrawTxt(g, text, fonts.tiny, fg, r, 1, 1);
    if (outW) *outW = w;
}

void App::DrawEmpty(Graphics& g, RectF r, const std::wstring& title, const std::wstring& sub) {
    float cx = r.X + r.Width / 2.0f;
    float cy = r.Y + r.Height / 2.0f;
    FillCircle(g, cx, cy - 54.0f, 34.0f, COL_SOFT);
    DrawIcon(g, 1, RectF(cx - 15.0f, cy - 69.0f, 30.0f, 30.0f), COL_MUTED, 2.0f);
    DrawTxt(g, title, fonts.h4, COL_INK, RectF(r.X, cy - 10.0f, r.Width, 26.0f), 1, 1);
    DrawTxt(g, sub, fonts.small, COL_MUTED, RectF(r.X, cy + 18.0f, r.Width, 22.0f), 1, 1);
}

void App::DrawPasswordBox(Graphics& g, RectF r, EditKind k, bool dots) {
    bool isActive = (activeEdit == k);
    FillRound(g, r, 12.0f, C(0xFFFFFF));
    StrokeRound(g, r, 12.0f, isActive ? accent : COL_BORDER, 255, isActive ? 1.6f : 1.0f);
    editReq[k] = RectF(r.X + 16.0f, r.Y + (r.Height - 24.0f) / 2.0f, r.Width - 32.0f, 24.0f);
    editReqValid[k] = true;
    if (!isActive) {
        if (dots && !passInput.empty()) {
            std::wstring s;
            for (size_t i = 0; i < passInput.size(); ++i) s += L'●';
            DrawTxt(g, s, fonts.body, COL_INK, RectF(r.X + 18.0f, r.Y, r.Width - 36.0f, r.Height), 0, 1);
        } else {
            DrawTxt(g, L"请输入访问口令", fonts.body, COL_MUTED, RectF(r.X + 18.0f, r.Y, r.Width - 36.0f, r.Height), 0, 1);
        }
    }
    AddHit(r, ACT_EDIT, (int)k);
}

// ================= 侧边栏 / 顶栏 =================

// ================= 侧边栏 =================

// 侧边栏内容（Logo、导航、今日卡片、页脚）
void App::DrawSidebarContent(Graphics& g) {
    // 侧栏 Logo：与程序图标完全一致（黑底白字手写“侨”，内嵌 PNG），按逻辑尺寸 40x40 绘制
    RectF logo(22, 26, 40, 40);
    if (logoBmp) {
        Gdiplus::InterpolationMode oldMode = g.GetInterpolationMode();
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.DrawImage(logoBmp, logo);
        g.SetInterpolationMode(oldMode);
    } else {
        GradRound(g, logo, 12.0f, 0x1A1A1A, 0x000000, 45.0f);
        DrawTxt(g, L"研", fonts.h3, 0xFFFFFF, logo, 1, 1);
    }
    DrawTxt(g, L"侨の小窝", fonts.h3, 0xFFFFFF, RectF(72, 32, 140, 28), 0, 1);

    static const wchar_t* names[6] = { L"学习总览", L"刷题练习", L"错题本", L"笔记本", L"学习统计", L"设置" };
    float y = 106.0f;
    for (int i = 0; i < 6; ++i) {
        RectF r(14, y, SIDEBAR_W - 28, 46);
        bool sel = ((int)page == i);
        bool hot = Hot(ACT_NAV, i);
        if (sel) {
            GradRound(g, r, 12.0f, 0xFFFFFF, 0xDADADA, 90.0f);
        } else if (hot) {
            FillRound(g, r, 12.0f, 0xFFFFFF, 20);
        }
        unsigned tcol = sel ? 0x101010u : 0xD6D6D6u;
        int ta = sel ? 255 : (hot ? 235 : 185);
        DrawIcon(g, i, RectF(r.X + 16, r.Y + 13, 20, 20), tcol, 1.8f, ta);
        DrawTxt(g, names[i], sel ? fonts.h4 : fonts.body, tcol, RectF(r.X + 50, r.Y, 140, 46), 0, 1, false, false, ta);
        y += 52.0f;
    }

    // 底部今日卡片
    float bh = 96.0f;
    RectF card(14, H - bh - 36.0f, SIDEBAR_W - 28, bh);
    FillRound(g, card, 14.0f, 0xFFFFFF, 16);
    DrawTxt(g, L"今日刷题", fonts.tiny, 0xFFFFFF, RectF(card.X + 16, card.Y + 12, 120, 18), 0, 1, false, false, 170);
    int tc = TodayCount();
    std::wstring num = std::to_wstring(tc);
    DrawTxt(g, num, fonts.h2, 0xFFFFFF, RectF(card.X + 16, card.Y + 30, 100, 30), 0, 1);
    float nw = MeasureTxtW(g, num, fonts.h2);
    DrawTxt(g, L"/ 30 题", fonts.tiny, 0xFFFFFF, RectF(card.X + 22 + nw, card.Y + 34, 70, 22), 0, 1, false, false, 175);
    ProgressBar(g, RectF(card.X + 16, card.Y + bh - 24, card.Width - 32, 6), tc / 30.0f, 0xFFFFFF, 0xFFFFFF, 60);

    DrawTxt(g, L"v1.4 · 数据仅保存在本机", fonts.tiny, 0xFFFFFF, RectF(0, H - 26.0f, SIDEBAR_W, 16), 1, 1, false, false, 120);
}

void App::DrawSidebar(Graphics& g) {
    // 纯深色侧边栏：炭黑到深灰的竖直渐变，无星点 / 流星装饰
    GradRect(g, RectF(0, 0, SIDEBAR_W, (float)H), 0x0A0A0A, 0x202020, 90.0f);

    // 导航热区
    for (int i = 0; i < 6; ++i) AddHit(RectF(14, 106.0f + i * 52.0f, SIDEBAR_W - 28, 46), ACT_NAV, i);

    DrawSidebarContent(g);
}

// 右上角自绘窗口按钮：最小化 / 最大化(还原) / 关闭 —— 去掉系统标题栏后融入软件界面
void App::DrawWindowButtons(Graphics& g) {
    bool darkBg = (mode != 2);          // 引导 / 登录页是深色背景，其余为纸白背景
    unsigned glyphRgb = darkBg ? 0xFFFFFFu : 0x161616u;
    int baseAlpha = darkBg ? 205 : 200;
    bool zoomed = IsMaximized();
    static const int ids[3] = { ACT_WIN_MIN, ACT_WIN_MAX, ACT_WIN_CLOSE };

    for (int i = 0; i < 3; ++i) {
        RectF r = WinBtnRect(i);
        if (r.X < 0 || r.X + r.Width > (float)W + 1.0f) continue;
        AddHit(r, ids[i], 0);

        bool hot = Hot(ids[i], 0);
        bool down = mouseDown && pressId == ids[i];
        bool closeBtn = (i == 2);
        float cx = r.X + r.Width * 0.5f;
        float cy = r.Y + r.Height * 0.5f;

        unsigned fg = glyphRgb;
        int fgAlpha = baseAlpha;
        if (closeBtn && (hot || down)) {
            // 关闭键悬停 / 按下：墨色块 + 反白叉（深色页反之）
            FillRound(g, r, 9.0f, darkBg ? 0xFFFFFFu : (down ? 0x3A3A3Au : 0x141414u), 255);
            fg = darkBg ? 0x141414u : 0xFFFFFFu;
            fgAlpha = 255;
        } else if (hot || down) {
            FillRound(g, r, 9.0f, glyphRgb, darkBg ? (down ? 46 : 28) : (down ? 30 : 16));
            fgAlpha = 238;
        }

        Pen pen(C(fg, fgAlpha), 1.4f);
        pen.SetStartCap(LineCapRound);
        pen.SetEndCap(LineCapRound);
        if (i == 0) {
            // 最小化：一横
            g.DrawLine(&pen, cx - 5.4f, cy, cx + 5.4f, cy);
        } else if (i == 1) {
            if (!zoomed) {
                // 最大化：空心方框
                GraphicsPath p;
                RoundPath(p, RectF(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f), 1.6f);
                g.DrawPath(&pen, &p);
            } else {
                // 还原：前块 + 后块露出的上 / 右边
                GraphicsPath p;
                RoundPath(p, RectF(cx - 5.4f, cy - 2.4f, 8.0f, 8.0f), 1.4f);
                g.DrawPath(&pen, &p);
                g.DrawLine(&pen, cx - 2.2f, cy - 2.4f, cx - 2.2f, cy - 5.6f);
                g.DrawLine(&pen, cx - 2.2f, cy - 5.6f, cx + 5.6f, cy - 5.6f);
                g.DrawLine(&pen, cx + 5.6f, cy - 5.6f, cx + 5.6f, cy + 2.2f);
                g.DrawLine(&pen, cx + 5.6f, cy + 2.2f, cx + 2.6f, cy + 2.2f);
            }
        } else {
            // 关闭：叉
            g.DrawLine(&pen, cx - 4.8f, cy - 4.8f, cx + 4.8f, cy + 4.8f);
            g.DrawLine(&pen, cx + 4.8f, cy - 4.8f, cx - 4.8f, cy + 4.8f);
        }
    }
}

void App::DrawTopbar(Graphics& g, RectF area) {
    static const wchar_t* titles[6] = { L"学习总览", L"刷题练习", L"错题本", L"笔记本", L"学习统计", L"设置" };
    static const wchar_t* subs[6] = {
        L"今天也要稳稳推进",
        L"考研数学（一 / 二 / 三）· 408 计算机学科专业基础综合",
        L"把错过的地方，变成得分点",
        L"记录思路与易错点，随时回看",
        L"看见自己的每一分积累",
        L"外观 · 访问口令 · 数据"
    };
    DrawTxt(g, titles[page], fonts.h2, COL_INK, RectF(CONTENT_L, 18, 520, 34), 0, 1);
    DrawTxt(g, subs[page], fonts.small, COL_MUTED, RectF(CONTENT_L, 52, area.Width - 340.0f - WINBTN_TOTAL, 22), 0, 1, false, true);

    int streak = Streak();
    std::wstring st = L"连续打卡 " + std::to_wstring(streak) + L" 天";
    float stw = MeasureTxtW(g, st, fonts.smallB) + 44.0f;
    float dw = 146.0f;
    float rightX = (float)W - CONTENT_R - WINBTN_TOTAL - 10.0f;   // 给右上角自绘窗口按钮让出位置
    RectF r2(rightX - dw, 24, dw, 34);
    FillRound(g, r2, 17.0f, 0xFFFFFFu);
    StrokeRound(g, r2, 17.0f, COL_BORDER, 255, 1.0f);
    std::wstring dt = FmtMonthDay(NowTs()) + L" · " + WeekDayName(NowTs());
    DrawTxt(g, dt, fonts.small, COL_INK2, r2, 1, 1);

    RectF r1(rightX - dw - 10 - stw, 24, stw, 34);
    FillRound(g, r1, 17.0f, 0xFFFFFFu);
    StrokeRound(g, r1, 17.0f, COL_BORDER, 255, 1.0f);
    FillCircle(g, r1.X + 18, r1.Y + 17, 4.5f, COL_AMBER);
    DrawTxt(g, st, fonts.smallB, COL_INK, RectF(r1.X + 30, r1.Y, stw - 36, 34), 0, 1);
}

// ================= 总览 =================

void App::DrawDash(Graphics& g, RectF area, float sy) {
    float x = area.X, w = area.Width;
    float maxS = contentH[PG_DASH] - area.Height;
    if (maxS < 0) maxS = 0;
    if (sy > maxS) { sy = maxS; scroll[PG_DASH] = (int)sy; }
    float y = area.Y - sy;
    float top = y;

    // Hero
    RectF hero(x, y, w, 152);
    Shadow(g, hero, 18.0f, 2);
    GradRound(g, hero, 18.0f, accent, accent2, 30.0f);
    g.SetClip(hero);
    FillCircle(g, x + w - 50, y + 6, 112, 0xFFFFFF, 18);
    FillCircle(g, x + w - 168, y + 132, 70, 0xFFFFFF, 12);
    FillCircle(g, x + 30, y + 168, 84, 0xFFFFFF, 8);
    g.ResetClip();

    int hour = LocalTm(NowTs()).tm_hour;
    std::wstring greet = hour < 5 ? L"夜深了" : (hour < 11 ? L"早上好" : (hour < 13 ? L"中午好" : (hour < 18 ? L"下午好" : L"晚上好")));
    std::wstring userName = settings.user.empty() ? L"同学" : settings.user;
    int tc = TodayCount();
    int tcor = TodayCorrect();
    DrawTxt(g, greet + L"，" + userName, fonts.hero, 0xFFFFFF, RectF(x + 32, y + 22, w - 420, 40), 0, 1);
    std::wstring sub = L"今天已刷 " + std::to_wstring(tc) + L" 题 · 正确率 " + Pct(tcor, tc) + L" · 连续学习 " + std::to_wstring(Streak()) + L" 天";
    DrawTxt(g, sub, fonts.small, 0xFFFFFF, RectF(x + 34, y + 68, w - 420, 22), 0, 1, false, false, 220);
    DrawButton(g, RectF(x + 32, y + 98, 132, 40), L"开始刷题 →", 4, ACT_QUICK_START, 0);

    RectF tp(x + w - 268, y + 28, 236, 96);
    FillRound(g, tp, 14.0f, 0xFFFFFF, 36);
    DrawTxt(g, L"今日目标", fonts.tiny, 0xFFFFFF, RectF(tp.X + 18, tp.Y + 12, 120, 18), 0, 1, false, false, 205);
    DrawTxt(g, std::to_wstring(tc) + L" / 30 题", fonts.h2, 0xFFFFFF, RectF(tp.X + 18, tp.Y + 30, 190, 30), 0, 1);
    ProgressBar(g, RectF(tp.X + 18, tp.Y + 72, tp.Width - 36, 8), tc / 30.0f, 0xFFFFFF, 0xFFFFFF, 72);

    y += 152 + 16;

    // 统计卡
    struct SC { std::wstring label; std::wstring val; unsigned tint; unsigned fg; int icon; };
    int total = (int)records.size();
    int corr = TotalCorrect();
    SC cards[4];
    cards[0].label = L"累计答题"; cards[0].val = std::to_wstring(total) + L" 题"; cards[0].tint = accentSoft; cards[0].fg = accent; cards[0].icon = 1;
    cards[1].label = L"总正确率"; cards[1].val = Pct(corr, total); cards[1].tint = COL_GREEN_BG; cards[1].fg = COL_GREEN; cards[1].icon = 4;
    cards[2].label = L"待巩固错题"; cards[2].val = std::to_wstring(WrongPending()) + L" 题"; cards[2].tint = COL_RED_BG; cards[2].fg = COL_RED; cards[2].icon = 2;
    cards[3].label = L"笔记"; cards[3].val = std::to_wstring((int)notes.size()) + L" 篇"; cards[3].tint = COL_AMBER_BG; cards[3].fg = COL_AMBER; cards[3].icon = 3;

    float gap = 16.0f, cw = (w - gap * 3) / 4.0f, chh = 108.0f;
    for (int i = 0; i < 4; ++i) {
        RectF c(x + i * (cw + gap), y, cw, chh);
        Shadow(g, c, 16.0f, 1);
        FillRound(g, c, 16.0f, C(COL_SURFACE));
        StrokeRound(g, c, 16.0f, COL_BORDER, 140);
        RectF tile(c.X + 18, c.Y + 32, 44, 44);
        FillRound(g, tile, 12.0f, C(cards[i].tint));
        DrawIcon(g, cards[i].icon, RectF(tile.X + 11, tile.Y + 11, 22, 22), cards[i].fg, 1.8f);
        DrawTxt(g, cards[i].val, fonts.num, COL_INK, RectF(c.X + 76, c.Y + 18, cw - 88, 40), 0, 1, false, true);
        DrawTxt(g, cards[i].label, fonts.small, COL_MUTED, RectF(c.X + 76, c.Y + 62, cw - 88, 22), 0, 1, false, true);
    }
    y += chh + 16;

    // 科目掌握 + 最近错题
    float lw = (w - 16.0f) * 0.56f, rw = w - 16.0f - lw;
    float rh = 334.0f;
    RectF lc(x, y, lw, rh);
    Shadow(g, lc, 16.0f, 1);
    FillRound(g, lc, 16.0f, C(COL_SURFACE));
    StrokeRound(g, lc, 16.0f, COL_BORDER, 140);
    DrawTxt(g, L"科目掌握", fonts.h3, COL_INK, RectF(lc.X + 24, lc.Y + 16, 200, 26), 0, 1);
    DrawTxt(g, L"按已做题数统计", fonts.tiny, COL_MUTED, RectF(lc.X + lw - 130, lc.Y + 18, 108, 20), 2, 1);
    float ry = lc.Y + 58;
    for (int s = 0; s < 7; ++s) {
        int tot = SubjectTotal(s), done = 0, cs = 0;
        SubjectAcc(s, &done, &cs);
        DrawTxt(g, kSubjects[s], fonts.small, COL_INK2, RectF(lc.X + 24, ry, 100, 24), 0, 1);
        float bx = lc.X + 132, bw = lw - 132 - 148;
        ProgressBar(g, RectF(bx, ry + 8, bw, 8), tot > 0 ? (float)done / (float)tot : 0.0f, accent, COL_SOFT);
        std::wstring t = std::to_wstring(done) + L"/" + std::to_wstring(tot) + L" · " + Pct(cs, done);
        DrawTxt(g, t, fonts.tiny, COL_MUTED, RectF(lc.X + lw - 116, ry, 92, 24), 2, 1);
        ry += 38.0f;
    }

    RectF rc(x + lw + 16, y, rw, rh);
    Shadow(g, rc, 16.0f, 1);
    FillRound(g, rc, 16.0f, C(COL_SURFACE));
    StrokeRound(g, rc, 16.0f, COL_BORDER, 140);
    DrawTxt(g, L"最近错题", fonts.h3, COL_INK, RectF(rc.X + 24, rc.Y + 16, 200, 26), 0, 1);
    DrawTxt(g, L"查看全部 →", fonts.tiny, accent, RectF(rc.X + rw - 108, rc.Y + 20, 86, 20), 2, 1);
    AddHit(RectF(rc.X + rw - 120, rc.Y + 8, 100, 38), ACT_JUMP_WRONG, 0);

    std::vector<int> ord;
    for (int i = 0; i < (int)wrongs.size(); ++i) ord.push_back(i);
    std::sort(ord.begin(), ord.end(), [this](int a, int b) { return wrongs[a].lastWrong > wrongs[b].lastWrong; });
    float wy = rc.Y + 56;
    int shown = 0;
    for (size_t k = 0; k < ord.size() && shown < 5; ++k) {
        int wi = ord[k];
        int qi = FindQ(wrongs[wi].qid);
        if (qi < 0) continue;
        const Question& q = bank[qi];
        RectF row(rc.X + 16, wy, rw - 32, 48);
        bool hot = Hot(ACT_WRONG_OPEN, wi);
        if (hot) FillRound(g, row, 10.0f, C(COL_SOFT2));
        FillCircle(g, row.X + 14, row.Y + 16, 4.0f, wrongs[wi].mastered ? COL_GREEN : COL_RED);
        DrawTxt(g, OneLine(q.stem), fonts.small, COL_INK, RectF(row.X + 28, row.Y + 4, row.Width - 36, 22), 0, 1, false, true);
        std::wstring meta = q.subject + L" · " + std::to_wstring(q.year) + L" · 错 " + std::to_wstring(wrongs[wi].wrongCount) + L" 次";
        DrawTxt(g, meta, fonts.tiny, COL_MUTED, RectF(row.X + 28, row.Y + 25, row.Width - 36, 18), 0, 1, false, true);
        AddHit(row, ACT_WRONG_OPEN, wi);
        wy += 51.0f;
        ++shown;
    }
    if (shown == 0) {
        DrawTxt(g, L"暂无错题，继续保持！", fonts.small, COL_MUTED, RectF(rc.X + 16, rc.Y + 120, rw - 32, 24), 1, 1);
        DrawTxt(g, L"答错的题目会自动收录到这里", fonts.tiny, COL_MUTED, RectF(rc.X + 16, rc.Y + 148, rw - 32, 20), 1, 1);
    }

    y += rh + 16;

    // 快捷入口
    float qw = (w - 16.0f) / 2.0f;
    RectF q1(x, y, qw, 92), q2(x + qw + 16, y, qw, 92);
    bool h1 = Hot(ACT_QUICK_START, 0), h2 = Hot(ACT_QUICK_NOTE, 0);
    Shadow(g, q1, 16.0f, 1);
    FillRound(g, q1, 16.0f, C(h1 ? COL_SOFT2 : COL_SURFACE));
    StrokeRound(g, q1, 16.0f, h1 ? accent : COL_BORDER, h1 ? 200 : 140);
    RectF t1(q1.X + 22, q1.Y + 24, 44, 44);
    FillRound(g, t1, 12.0f, C(accentSoft));
    DrawIcon(g, 1, RectF(t1.X + 11, t1.Y + 11, 22, 22), accent, 1.8f);
    DrawTxt(g, L"继续刷题", fonts.h4, COL_INK, RectF(q1.X + 82, q1.Y + 20, 200, 24), 0, 1);
    DrawTxt(g, L"从上次的进度接着练", fonts.small, COL_MUTED, RectF(q1.X + 82, q1.Y + 46, 260, 22), 0, 1);
    DrawTxt(g, L"→", fonts.h2, accent, RectF(q1.X + qw - 52, q1.Y, 36, 92), 1, 1);
    AddHit(q1, ACT_QUICK_START, 0);

    Shadow(g, q2, 16.0f, 1);
    FillRound(g, q2, 16.0f, C(h2 ? COL_SOFT2 : COL_SURFACE));
    StrokeRound(g, q2, 16.0f, h2 ? accent : COL_BORDER, h2 ? 200 : 140);
    RectF t2(q2.X + 22, q2.Y + 24, 44, 44);
    FillRound(g, t2, 12.0f, C(COL_AMBER_BG));
    DrawIcon(g, 3, RectF(t2.X + 11, t2.Y + 11, 22, 22), COL_AMBER, 1.8f);
    DrawTxt(g, L"写一条笔记", fonts.h4, COL_INK, RectF(q2.X + 82, q2.Y + 20, 200, 24), 0, 1);
    DrawTxt(g, L"随手记下思路与易错点", fonts.small, COL_MUTED, RectF(q2.X + 82, q2.Y + 46, 260, 22), 0, 1);
    DrawTxt(g, L"→", fonts.h2, COL_AMBER, RectF(q2.X + qw - 52, q2.Y, 36, 92), 1, 1);
    AddHit(q2, ACT_QUICK_NOTE, 0);

    y += 92;
    contentH[PG_DASH] = (y + 8) - top;
}

// ================= 刷题 =================

void App::DrawPractice(Graphics& g, RectF area, float sy) {
    float x = area.X, w = area.Width;
    float maxS = contentH[PG_PRACTICE] - area.Height;
    if (maxS < 0) maxS = 0;
    if (sy > maxS) { sy = maxS; scroll[PG_PRACTICE] = (int)sy; }
    float y = area.Y - sy;
    float top = y;

    // ---------- 筛选卡 ----------
    RectF fcard(x, y, w, 108);
    Shadow(g, fcard, 16.0f, 1);
    FillRound(g, fcard, 16.0f, C(COL_SURFACE));
    StrokeRound(g, fcard, 16.0f, COL_BORDER, 140);

    DrawTxt(g, L"科目", fonts.small, COL_MUTED, RectF(x + 20, y + 15, 44, 30), 0, 1);
    float cx = x + 62;
    static const wchar_t* subjAll[8] = { L"全部", L"数学一", L"数学二", L"数学三", L"数据结构", L"计算机组成原理", L"操作系统", L"计算机网络" };
    for (int i = 0; i < 8; ++i) {
        float cw = ChipW(g, subjAll[i]);
        DrawChip(g, cx, y + 15, subjAll[i], fSubject == i, ACT_FILTER_SUBJECT, i, true);
        cx += cw + 8;
    }
    std::wstring info = L"共 " + std::to_wstring((int)filtered.size()) + L" 题";
    DrawTxt(g, info, fonts.small, COL_MUTED, RectF(x + w - 140, y + 15, 116, 30), 2, 1);

    float yc2 = y + 59;
    DrawTxt(g, L"年份", fonts.small, COL_MUTED, RectF(x + 20, yc2, 44, 30), 0, 1);
    cx = x + 62;
    {
        float cw = ChipW(g, L"全部");
        DrawChip(g, cx, yc2, L"全部", fYear == 0, ACT_FILTER_YEAR, 0, true);
        cx += cw + 8;
        for (int i = 0; i < 3; ++i) {
            std::wstring t = std::to_wstring(kYears[i]);
            float cw2 = ChipW(g, t);
            DrawChip(g, cx, yc2, t, fYear == kYears[i], ACT_FILTER_YEAR, kYears[i], true);
            cx += cw2 + 8;
        }
    }
    cx += 26;
    DrawTxt(g, L"题型", fonts.small, COL_MUTED, RectF(cx, yc2, 44, 30), 0, 1);
    cx += 42;
    {
        float cw = ChipW(g, L"全部");
        DrawChip(g, cx, yc2, L"全部", fType == 0, ACT_FILTER_TYPE, 0, true);
        cx += cw + 8;
        for (int i = 0; i < kTypeCount; ++i) {
            float cw2 = ChipW(g, kTypes[i]);
            DrawChip(g, cx, yc2, kTypes[i], fType == i + 1, ACT_FILTER_TYPE, i + 1, true);
            cx += cw2 + 8;
        }
    }

    y += 108 + 14;

    const Question* q = CurQ();
    if (!q) {
        RectF c(x, y, w, 260);
        Shadow(g, c, 16.0f, 1);
        FillRound(g, c, 16.0f, C(COL_SURFACE));
        StrokeRound(g, c, 16.0f, COL_BORDER, 140);
        DrawEmpty(g, RectF(c.X, c.Y, c.Width, 178), L"没有符合条件的题目", L"换一个筛选条件，或重置筛选查看全部题目");
        DrawButton(g, RectF(x + w / 2 - 70, y + 186, 140, 40), L"重置筛选", 0, ACT_RESET_FILTER, 0);
        contentH[PG_PRACTICE] = (y + 260) - top + 8;
        return;
    }

    // ---------- 布局计算 ----------
    float pad = 26.0f;
    float cwid = w - pad * 2;
    float metaH = 26.0f;
    std::wstring stem = q->stem;
    float stemH = MeasureTxtH(g, stem, fonts.bodyL, cwid);
    bool isObj = !IsSubjType(q->type);
    std::vector<float> optH;
    float optsH = 0.0f;
    if (isObj) {
        for (size_t i = 0; i < q->options.size(); ++i) {
            float th = MeasureTxtH(g, q->options[i], fonts.body, cwid - 48 - 14);
            float oh = th + 20.0f;
            if (oh < 48.0f) oh = 48.0f;
            optH.push_back(oh);
            optsH += oh + 10.0f;
        }
    }
    bool reveal = isObj && submitted;
    float ansH = 0.0f;
    if (!isObj && showAns) {
        float ath = MeasureTxtH(g, q->answer, fonts.body, cwid - 32);
        ansH = 12.0f + 22.0f + 4.0f + ath + 14.0f;
    }
    bool fb = isObj ? submitted : selfDone;
    float fbH = fb ? 52.0f : 0.0f;
    float anH = 0.0f;
    if (fb) {
        float ath = MeasureTxtH(g, q->analysis, fonts.body, cwid - 32);
        anH = 12.0f + 22.0f + 4.0f + ath + 14.0f;
    }
    float btnH = 42.0f;
    float totalH = pad + metaH + 10.0f + stemH + 10.0f;
    if (optsH > 0) totalH += optsH + 4.0f;
    if (ansH > 0) totalH += ansH + 14.0f;
    if (fbH > 0) totalH += fbH + 12.0f;
    if (anH > 0) totalH += anH + 14.0f;
    totalH += btnH + pad;

    RectF qc(x, y, w, totalH);
    Shadow(g, qc, 16.0f, 1);
    FillRound(g, qc, 16.0f, C(COL_SURFACE));
    StrokeRound(g, qc, 16.0f, COL_BORDER, 140);

    float cy = y + pad;

    // 元信息行
    float tx = x + pad, tw = 0.0f;
    DrawTag(g, tx, cy, std::to_wstring(q->year), COL_INK2, 0xF0F0F0, &tw); tx += tw + 8;
    DrawTag(g, tx, cy, q->subject, accent, accentSoft, &tw); tx += tw + 8;
    if (!q->tag.empty()) { DrawTag(g, tx, cy, q->tag, COL_AMBER, COL_AMBER_BG, &tw); tx += tw + 8; }
    DrawTag(g, tx, cy, q->type, IsSubjType(q->type) ? COL_PURPLE : COL_TEAL, IsSubjType(q->type) ? COL_PURPLE_BG : COL_TEAL_BG);
    std::wstring prog = L"第 " + std::to_wstring(curQ + 1) + L" / " + std::to_wstring((int)filtered.size()) + L" 题";
    DrawTxt(g, prog, fonts.small, COL_MUTED, RectF(x + w - pad - 150, cy, 150, 24), 2, 1);
    cy += metaH + 10.0f;

    // 题干
    DrawTxt(g, stem, fonts.bodyL, COL_INK, RectF(x + pad, cy, cwid, stemH + 2), 0, 0, true);
    cy += stemH + 10.0f;

    // 选项
    if (isObj) {
        for (size_t i = 0; i < q->options.size(); ++i) {
            RectF orc(x + pad, cy, cwid, optH[i]);
            bool isPicked = std::find(picked.begin(), picked.end(), (int)i) != picked.end();
            bool correctOpt = false;
            if (reveal) {
                wchar_t letter = (wchar_t)(L'A' + i);
                correctOpt = q->answer.find(letter) != std::wstring::npos;
            }
            bool hot = (!reveal && !submitted) && Hot(ACT_PICK_OPTION, (int)i);
            unsigned bg = 0xF8F8F8, bd = 0xE6E6E6, letterBg = 0xEAEAEA, letterFg = COL_INK2;
            if (reveal) {
                if (correctOpt) { bg = COL_GREEN_BG; bd = COL_GREEN; letterBg = COL_GREEN; letterFg = 0xFFFFFF; }
                else if (isPicked) { bg = COL_RED_BG; bd = COL_RED; letterBg = COL_RED; letterFg = 0xFFFFFF; }
            } else if (isPicked) {
                bg = accentSoft; bd = accent; letterBg = accent; letterFg = 0xFFFFFF;
            } else if (hot) {
                bg = 0xFFFFFF; bd = accent;
            }
            FillRound(g, orc, 12.0f, C(bg));
            StrokeRound(g, orc, 12.0f, bd, 255, (isPicked || (hot && !isPicked)) ? 1.5f : 1.0f);

            float ld = 26.0f;
            float lcy = orc.Y + optH[i] / 2.0f;
            FillCircle(g, orc.X + 25, lcy, ld / 2, letterBg);
            std::wstring L(1, (wchar_t)(L'A' + i));
            DrawTxt(g, L, fonts.smallB, letterFg, RectF(orc.X + 25 - 13, lcy - 13, 26, 26), 1, 1);
            unsigned tcol = COL_INK;
            if (reveal && isPicked && !correctOpt) tcol = COL_RED;
            DrawTxt(g, q->options[i], fonts.body, tcol, RectF(orc.X + 48, orc.Y, orc.Width - 48 - 12, optH[i]), 0, 1, true);
            if (!reveal) AddHit(orc, ACT_PICK_OPTION, (int)i);
            cy += optH[i] + 10.0f;
        }
        cy += 4.0f;
    }

    // 解答题参考答案
    if (!isObj && showAns) {
        RectF p(x + pad, cy, cwid, ansH);
        FillRound(g, p, 12.0f, C(COL_SOFT2));
        DrawTxt(g, L"参考答案", fonts.smallB, accent, RectF(p.X + 16, p.Y + 12, 200, 22), 0, 1);
        DrawTxt(g, q->answer, fonts.body, COL_INK, RectF(p.X + 16, p.Y + 38, cwid - 32, ansH - 50), 0, 0, true);
        cy += ansH + 14.0f;
    }

    // 反馈条
    if (fb) {
        bool ok = isObj ? IsCorrectPick(*q) : selfOk;
        RectF p(x + pad, cy, cwid, fbH);
        FillRound(g, p, 12.0f, C(ok ? COL_GREEN_BG : COL_RED_BG));
        FillCircle(g, p.X + 30, p.Y + 26, 13.0f, ok ? COL_GREEN : COL_RED);
        if (ok) DrawCheck(g, p.X + 30, p.Y + 26, 13.0f, 0xFFFFFF, 255, 2.2f);
        else DrawCross(g, p.X + 30, p.Y + 26, 11.0f, 0xFFFFFF, 255, 2.2f);
        std::wstring msg;
        if (isObj) {
            if (ok) msg = L"回答正确，继续保持！";
            else msg = L"回答错误 · 正确答案：" + q->answer + L"，已自动加入错题本";
        } else {
            msg = ok ? L"自评：答对了，继续保持！" : L"自评：答错了，已自动加入错题本";
        }
        DrawTxt(g, msg, fonts.h4, ok ? 0x1C1C1C : COL_RED, RectF(p.X + 54, p.Y, cwid - 70, fbH), 0, 1, false, true);
        cy += fbH + 12.0f;
    }

    // 解析
    if (anH > 0) {
        RectF p(x + pad, cy, cwid, anH);
        FillRound(g, p, 12.0f, C(COL_SOFT2));
        DrawTxt(g, L"解析", fonts.smallB, accent, RectF(p.X + 16, p.Y + 12, 200, 22), 0, 1);
        DrawTxt(g, q->analysis, fonts.body, COL_INK2, RectF(p.X + 16, p.Y + 38, cwid - 32, anH - 50), 0, 0, true);
        cy += anH + 14.0f;
    }

    // 操作行
    float by = cy + 1;
    DrawButton(g, RectF(x + pad, by, 98, btnH), L"← 上一题", 1, ACT_PREV, 0, curQ > 0);
    DrawButton(g, RectF(x + pad + 108, by, 98, btnH), L"下一题 →", 1, ACT_NEXT, 0, curQ + 1 < (int)filtered.size());

    float rx = x + w - pad;
    if (!isObj) {
        if (!showAns) {
            rx -= 148;
            DrawButton(g, RectF(rx, by, 148, btnH), L"显示参考答案", 0, ACT_SHOW_ANSWER, 0);
        } else if (!selfDone) {
            rx -= 246;
            DrawButton(g, RectF(rx, by, 118, btnH), L"我答对了", 5, ACT_SELF_RIGHT, 0);
            DrawButton(g, RectF(rx + 128, by, 118, btnH), L"我答错了", 3, ACT_SELF_WRONG, 0);
        } else {
            rx -= 118;
            DrawButton(g, RectF(rx, by, 118, btnH), L"下一题 →", 0, ACT_NEXT, 0, curQ + 1 < (int)filtered.size());
        }
    } else {
        if (!submitted) {
            rx -= 132;
            DrawButton(g, RectF(rx, by, 132, btnH), L"提交答案", 0, ACT_SUBMIT, 0, !picked.empty());
            if (picked.empty()) {
                std::wstring hint = L"请先选择答案（快捷键 A / B / C / D，回车提交）";
                if (q->type == L"多选") hint = L"多选题：请选出全部正确选项（快捷键 A / B / C / D，回车提交）";
                else if (q->type == L"判断") hint = L"请选择正确或错误（快捷键 A / B，回车提交）";
                DrawTxt(g, hint, fonts.tiny, COL_MUTED, RectF(x + pad + 180, by, rx - x - pad - 196, btnH), 2, 1, false, true);
            }
        } else {
            rx -= 118;
            DrawButton(g, RectF(rx, by, 118, btnH), L"下一题 →", 0, ACT_NEXT, 0, curQ + 1 < (int)filtered.size());
        }
    }

    contentH[PG_PRACTICE] = (y + totalH) - top + 8;
}

// ================= 错题本 =================

static float WrongDetail(Graphics& g, App* app, const Question& q, float px, float py, float pw, bool draw) {
    Fonts& f = app->fonts;
    float pad = 16.0f;
    float innerW = pw - pad * 2;
    float ix = px + pad;
    float y = py + 14.0f;
    if (!IsSubjType(q.type)) {
        for (size_t i = 0; i < q.options.size(); ++i) {
            std::wstring line = std::wstring(1, (wchar_t)(L'A' + i)) + L". " + q.options[i];
            float th = MeasureTxtH(g, line, f.small, innerW);
            bool isAns = q.answer.find((wchar_t)(L'A' + i)) != std::wstring::npos;
            if (draw) DrawTxt(g, line, isAns ? f.smallB : f.small, isAns ? COL_GREEN : COL_INK2, RectF(ix, y, innerW, th + 2), 0, 0, true);
            y += th + 4;
        }
        y += 4;
        if (draw) DrawTxt(g, L"正确答案：" + q.answer, f.smallB, COL_GREEN, RectF(ix, y, innerW, 22), 0, 1);
        y += 22 + 8;
    } else {
        if (draw) DrawTxt(g, L"参考答案", f.smallB, app->accent, RectF(ix, y, innerW, 22), 0, 1);
        y += 22 + 4;
        float ath = MeasureTxtH(g, q.answer, f.body, innerW);
        if (draw) DrawTxt(g, q.answer, f.body, COL_INK, RectF(ix, y, innerW, ath + 2), 0, 0, true);
        y += ath + 10;
    }
    if (draw) DrawTxt(g, L"解析", f.smallB, app->accent, RectF(ix, y, innerW, 22), 0, 1);
    y += 22 + 4;
    float anTH = MeasureTxtH(g, q.analysis, f.body, innerW);
    if (draw) DrawTxt(g, q.analysis, f.body, COL_INK2, RectF(ix, y, innerW, anTH + 2), 0, 0, true);
    y += anTH + 14;
    return y - py;
}

void App::DrawWrong(Graphics& g, RectF area, float sy) {
    float x = area.X, w = area.Width;
    float maxS = contentH[PG_WRONG] - area.Height;
    if (maxS < 0) maxS = 0;
    if (sy > maxS) { sy = maxS; scroll[PG_WRONG] = (int)sy; }
    float y = area.Y - sy;
    float top = y;

    // 搜索框
    RectF sb(x, y, 360, 42);
    bool sActive = (activeEdit == EK_SEARCH);
    FillRound(g, sb, 21.0f, C(0xFFFFFF));
    StrokeRound(g, sb, 21.0f, sActive ? accent : COL_BORDER, 255, sActive ? 1.6f : 1.0f);
    DrawIcon(g, 6, RectF(sb.X + 14, sb.Y + 12, 18, 18), COL_MUTED, 1.6f);
    editReq[EK_SEARCH] = RectF(sb.X + 40, sb.Y + 10, sb.Width - 56, 22);
    editReqValid[EK_SEARCH] = true;
    if (!sActive) {
        if (searchQ.empty()) DrawTxt(g, L"搜索错题（题干 / 科目 / 考点）", fonts.small, COL_MUTED, RectF(sb.X + 42, sb.Y, sb.Width - 56, 42), 0, 1);
        else DrawTxt(g, searchQ, fonts.small, COL_INK, RectF(sb.X + 42, sb.Y, sb.Width - 56, 42), 0, 1, false, true);
    }
    AddHit(sb, ACT_EDIT, EK_SEARCH);

    int pending = 0, mastered = 0;
    for (size_t i = 0; i < wrongs.size(); ++i) { if (wrongs[i].mastered) ++mastered; else ++pending; }
    std::wstring st = L"待巩固 " + std::to_wstring(pending) + L"  ·  已掌握 " + std::to_wstring(mastered);
    DrawTxt(g, st, fonts.small, COL_MUTED, RectF(x + w - 260, y, 260, 42), 2, 1);

    y += 42 + 16;

    if (wrongs.empty()) {
        RectF c(x, y, w, 300);
        Shadow(g, c, 16.0f, 1);
        FillRound(g, c, 16.0f, C(COL_SURFACE));
        StrokeRound(g, c, 16.0f, COL_BORDER, 140);
        DrawEmpty(g, RectF(c.X, c.Y + 10, c.Width, 190), L"错题本还是空的", L"答错的题目会自动收录到这里，回头再做一遍巩固它");
        DrawButton(g, RectF(x + w / 2 - 70, y + 218, 140, 40), L"去刷题", 0, ACT_JUMP_PRACTICE, 0);
        contentH[PG_WRONG] = (y + 300) - top + 8;
        return;
    }

    std::vector<int> wl;
    BuildWrongList(wl);
    if (wl.empty()) {
        RectF c(x, y, w, 220);
        Shadow(g, c, 16.0f, 1);
        FillRound(g, c, 16.0f, C(COL_SURFACE));
        StrokeRound(g, c, 16.0f, COL_BORDER, 140);
        DrawEmpty(g, c, L"没有找到匹配的错题", L"换个关键词试试，或清空搜索框");
        contentH[PG_WRONG] = (y + 220) - top + 8;
        return;
    }

    for (size_t k = 0; k < wl.size(); ++k) {
        int wi = wl[k];
        int qi = FindQ(wrongs[wi].qid);
        if (qi < 0) continue;
        const Question& q = bank[qi];
        bool exp = (wrongExpand == wi);
        float ph = 0.0f, expH = 0.0f;
        if (exp) {
            ph = WrongDetail(g, this, q, x + 20, 0.0f, w - 40, false);
            expH = 8.0f + ph + 10.0f;
        }
        float cardH = 96.0f + expH;
        RectF c(x, y, w, cardH);
        Shadow(g, c, 16.0f, 1);
        FillRound(g, c, 16.0f, C(COL_SURFACE));
        StrokeRound(g, c, 16.0f, exp ? accent : COL_BORDER, exp ? 180 : 140, exp ? 1.4f : 1.0f);
        AddHit(RectF(x, y, w, cardH), ACT_WRONG_TOGGLE, wi);

        bool ms = wrongs[wi].mastered;
        RectF tile(x + 22, y + 22, 40, 40);
        FillRound(g, tile, 12.0f, C(ms ? COL_GREEN_BG : COL_RED_BG));
        DrawIcon(g, 2, RectF(tile.X + 9, tile.Y + 9, 22, 22), ms ? COL_GREEN : COL_RED, 1.8f);

        DrawTxt(g, OneLine(q.stem), fonts.h4, COL_INK, RectF(x + 76, y + 14, w - 76 - 252, 26), 0, 1, false, true);
        std::wstring meta = q.subject + L" · " + std::to_wstring(q.year) + L" · " + q.type + L" · 错 " + std::to_wstring(wrongs[wi].wrongCount) + L" 次 · 最近 " + DateKey(wrongs[wi].lastWrong);
        DrawTxt(g, meta, fonts.tiny, COL_MUTED, RectF(x + 76, y + 43, w - 76 - 252, 20), 0, 1, false, true);
        float tgw = 0.0f;
        DrawTag(g, x + 76, y + 66, ms ? L"已掌握" : L"待巩固", ms ? COL_GREEN : COL_RED, ms ? COL_GREEN_BG : COL_RED_BG, &tgw);
        DrawTxt(g, exp ? L"收起解析 ▴" : L"展开解析 ▾", fonts.tiny, accent, RectF(x + 76 + tgw + 10, y + 66, 110, 24), 0, 1);

        // 右侧按钮（后加入热区，优先响应）
        float bh2 = 32.0f, byy = y + 28;
        float rx = x + w - 20;
        rx -= 56; DrawButton(g, RectF(rx, byy, 56, bh2), L"移除", 6, ACT_WRONG_REMOVE, wi);
        rx -= 8 + 96; DrawButton(g, RectF(rx, byy, 96, bh2), ms ? L"取消掌握" : L"标为掌握", 1, ACT_WRONG_MASTER, wi);
        rx -= 8 + 62; DrawButton(g, RectF(rx, byy, 62, bh2), L"重做", 0, ACT_WRONG_REDO, wi);

        if (exp) {
            RectF panel(x + 20, y + 104, w - 40, ph);
            FillRound(g, panel, 12.0f, C(COL_SOFT2));
            WrongDetail(g, this, q, x + 20, y + 104, w - 40, true);
        }
        y += cardH + 12.0f;
    }
    contentH[PG_WRONG] = (y + 4) - top;
}

// ================= 笔记本 =================

void App::DrawNotes(Graphics& g, RectF area) {
    float x = area.X, y = area.Y, w = area.Width, h = area.Height;
    contentH[PG_NOTES] = area.Height;
    float lw = 300.0f;

    // ---------- 左栏 ----------
    RectF lc(x, y, lw, h);
    Shadow(g, lc, 16.0f, 1);
    FillRound(g, lc, 16.0f, C(COL_SURFACE));
    StrokeRound(g, lc, 16.0f, COL_BORDER, 140);
    DrawTxt(g, L"我的笔记", fonts.h3, COL_INK, RectF(x + 18, y + 14, 160, 26), 0, 1);
    DrawTxt(g, std::to_wstring((int)notes.size()) + L" 篇", fonts.small, COL_MUTED, RectF(x + lw - 80, y + 16, 62, 22), 2, 1);
    DrawButton(g, RectF(x + 16, y + 50, lw - 32, 38), L"＋ 新建笔记", 0, ACT_NOTE_NEW, 0);

    RectF sb(x + 16, y + 98, lw - 32, 38);
    bool sActive = (activeEdit == EK_SEARCH);
    FillRound(g, sb, 19.0f, C(0xF4F4F4));
    StrokeRound(g, sb, 19.0f, sActive ? accent : 0xE2E2E2u, 255, sActive ? 1.5f : 1.0f);
    DrawIcon(g, 6, RectF(sb.X + 12, sb.Y + 11, 16, 16), COL_MUTED, 1.5f);
    editReq[EK_SEARCH] = RectF(sb.X + 36, sb.Y + 8, sb.Width - 48, 22);
    editReqValid[EK_SEARCH] = true;
    if (!sActive) {
        if (searchQ.empty()) DrawTxt(g, L"搜索笔记", fonts.small, COL_MUTED, RectF(sb.X + 36, sb.Y, sb.Width - 48, 38), 0, 1);
        else DrawTxt(g, searchQ, fonts.small, COL_INK, RectF(sb.X + 36, sb.Y, sb.Width - 48, 38), 0, 1, false, true);
    }
    AddHit(sb, ACT_EDIT, EK_SEARCH);

    float listTop = y + 148.0f;
    float listBot = y + h - 10.0f;
    std::vector<int> nl;
    std::wstring sq = TrimW(searchQ);
    for (int i = 0; i < (int)notes.size(); ++i) {
        if (sq.empty() || ContainsNoCase(notes[i].title, sq) || ContainsNoCase(notes[i].content, sq) || ContainsNoCase(notes[i].subject, sq)) nl.push_back(i);
    }
    {
        int listH = (int)(listBot - listTop);
        int maxS = (int)nl.size() * 78 - listH;
        if (maxS < 0) maxS = 0;
        if (noteScroll > maxS) noteScroll = maxS;
    }
    // 列表区域裁剪
    bool oldHasClip = hasClip;
    RectF oldClip = clipRect;
    g.SetClip(RectF(x + 6, listTop - 4.0f, lw - 12, listBot - listTop + 8.0f));
    hasClip = true;
    clipRect = RectF(x + 6, listTop - 4.0f, lw - 12, listBot - listTop + 8.0f);
    float iy = listTop - noteScroll;
    for (size_t k = 0; k < nl.size(); ++k) {
        int ni = nl[k];
        if (iy + 78.0f >= listTop - 10.0f && iy <= listBot + 10.0f) {
            RectF r(x + 12, iy, lw - 24, 70);
            bool sel = (noteSel == ni);
            bool hot = Hot(ACT_NOTE_SELECT, ni);
            FillRound(g, r, 12.0f, sel ? C(accentSoft) : C(hot ? COL_SOFT : 0xFFFFFFu));
            if (sel) FillRound(g, RectF(r.X + 2, r.Y + 14, 3.5f, r.Height - 28), 2.0f, C(accent));
            std::wstring tt = notes[ni].title.empty() ? L"未命名笔记" : notes[ni].title;
            DrawTxt(g, OneLine(tt), fonts.h4, sel ? accentDark : COL_INK, RectF(r.X + 16, r.Y + 8, r.Width - 28, 24), 0, 1, false, true);
            std::wstring pv = OneLine(notes[ni].content);
            if (pv.empty()) pv = L"（暂无内容）";
            DrawTxt(g, pv, fonts.small, COL_MUTED, RectF(r.X + 16, r.Y + 33, r.Width - 28, 20), 0, 1, false, true);
            std::wstring meta = FmtShort(notes[ni].updated) + L" · " + (notes[ni].subject.empty() ? L"通用" : notes[ni].subject);
            DrawTxt(g, meta, fonts.tiny, COL_MUTED, RectF(r.X + 16, r.Y + 52, r.Width - 28, 16), 0, 1, false, true);
            AddHit(r, ACT_NOTE_SELECT, ni);
        }
        iy += 78.0f;
    }
    g.SetClip(area);
    hasClip = oldHasClip;
    clipRect = oldClip;

    if (notes.empty()) {
        DrawTxt(g, L"还没有笔记", fonts.small, COL_MUTED, RectF(x + 16, listTop + 34, lw - 32, 24), 1, 1);
        DrawTxt(g, L"点击上方按钮新建一条", fonts.tiny, COL_MUTED, RectF(x + 16, listTop + 60, lw - 32, 20), 1, 1);
    } else if (nl.empty()) {
        DrawTxt(g, L"没有找到匹配的笔记", fonts.small, COL_MUTED, RectF(x + 16, listTop + 34, lw - 32, 24), 1, 1);
    }

    // ---------- 右栏 ----------
    float rx = x + lw + 16, rw = w - lw - 16;
    RectF rc(rx, y, rw, h);
    Shadow(g, rc, 16.0f, 1);
    FillRound(g, rc, 16.0f, C(COL_SURFACE));
    StrokeRound(g, rc, 16.0f, COL_BORDER, 140);

    if (noteSel < 0 || noteSel >= (int)notes.size()) {
        DrawEmpty(g, RectF(rx, y + 30, rw, h - 60), L"选择或新建一条笔记", L"笔记支持多行编辑，内容自动保存在本机 data\\notes.json");
        return;
    }

    float padx = 24.0f;
    // 标题输入区
    float ty = y + 16;
    bool tActive = (activeEdit == EK_NOTE_TITLE);
    RectF tr(rx + padx, ty, rw - padx * 2, 52);
    if (tActive) {
        FillRound(g, tr, 10.0f, C(0xF8F8F8));
        StrokeRound(g, tr, 10.0f, accent, 255, 1.4f);
    }
    editReq[EK_NOTE_TITLE] = RectF(tr.X + 10, tr.Y + (52.0f - 28.0f) / 2.0f, tr.Width - 20, 28.0f);
    editReqValid[EK_NOTE_TITLE] = true;
    if (!tActive) {
        if (noteTitleTmp.empty()) DrawTxt(g, L"请输入标题", fonts.h2, COL_MUTED, RectF(tr.X + 8, tr.Y, tr.Width - 16, 52), 0, 1);
        else DrawTxt(g, noteTitleTmp, fonts.h2, COL_INK, RectF(tr.X + 8, tr.Y, tr.Width - 16, 52), 0, 1, false, true);
    }
    AddHit(tr, ACT_EDIT, EK_NOTE_TITLE);

    // 分类
    float cy2 = ty + 52 + 12;
    DrawTxt(g, L"分类", fonts.small, COL_MUTED, RectF(rx + padx, cy2, 40, 28), 0, 1);
    float sx = rx + padx + 44;
    for (int i = 0; i < 5; ++i) {
        float cw2 = ChipW(g, kNoteSubjects[i]);
        DrawChip(g, sx, cy2, kNoteSubjects[i], noteSubject == i, ACT_NOTE_SUBJECT, i, true);
        sx += cw2 + 8;
    }

    // 正文
    float by2 = cy2 + 28 + 14;
    float bh2 = y + h - by2 - 58;
    if (bh2 < 100.0f) bh2 = 100.0f;
    RectF br(rx + padx, by2, rw - padx * 2, bh2);
    bool bActive = (activeEdit == EK_NOTE_BODY);
    FillRound(g, br, 12.0f, C(0xFFFFFF));
    StrokeRound(g, br, 12.0f, bActive ? accent : 0xE2E2E2u, 255, bActive ? 1.5f : 1.0f);
    editReq[EK_NOTE_BODY] = RectF(br.X + 12, br.Y + 10, br.Width - 12 - 28, br.Height - 20);
    editReqValid[EK_NOTE_BODY] = true;
    if (!bActive) {
        if (noteBodyTmp.empty()) {
            DrawTxt(g, L"在这里写下你的笔记……\n支持多行文本；点击即可编辑，内容会自动保存在本机。", fonts.body, COL_MUTED, RectF(br.X + 16, br.Y + 14, br.Width - 32, br.Height - 28), 0, 0, true);
        } else {
            g.SetClip(br);
            DrawTxt(g, noteBodyTmp, fonts.note, COL_INK, RectF(br.X + 16, br.Y + 12, br.Width - 32, br.Height - 24), 0, 0, true);
            g.SetClip(area);
        }
    }
    AddHit(br, ACT_EDIT, EK_NOTE_BODY);

    // 底部
    float fy = y + h - 46;
    std::wstring stxt = noteDirty ? L"有未保存的修改" : (L"已保存 · " + FmtShort(notes[noteSel].updated));
    DrawTxt(g, stxt, fonts.tiny, noteDirty ? COL_AMBER : COL_MUTED, RectF(rx + padx, fy, rw - padx * 2 - 200, 36), 0, 1);
    DrawButton(g, RectF(rx + rw - padx - 176, fy + 1, 72, 34), L"删除", 6, ACT_NOTE_DELETE, 0);
    DrawButton(g, RectF(rx + rw - padx - 96, fy + 1, 96, 34), L"保存笔记", 0, ACT_NOTE_SAVE, 0);
}

// ================= 统计 =================

void App::DrawStats(Graphics& g, RectF area, float sy) {
    float x = area.X, w = area.Width;
    float maxS = contentH[PG_STATS] - area.Height;
    if (maxS < 0) maxS = 0;
    if (sy > maxS) { sy = maxS; scroll[PG_STATS] = (int)sy; }
    float y = area.Y - sy;
    float top = y;

    int total = (int)records.size();
    int corr = TotalCorrect();
    int mastered = 0;
    for (size_t i = 0; i < wrongs.size(); ++i) if (wrongs[i].mastered) ++mastered;

    struct SC { std::wstring label; std::wstring val; unsigned tint; unsigned fg; int icon; };
    SC cards[4];
    cards[0].label = L"累计答题"; cards[0].val = std::to_wstring(total) + L" 题"; cards[0].tint = accentSoft; cards[0].fg = accent; cards[0].icon = 1;
    cards[1].label = L"总正确率"; cards[1].val = Pct(corr, total); cards[1].tint = COL_GREEN_BG; cards[1].fg = COL_GREEN; cards[1].icon = 4;
    cards[2].label = L"待巩固错题"; cards[2].val = std::to_wstring(WrongPending()) + L" 题"; cards[2].tint = COL_RED_BG; cards[2].fg = COL_RED; cards[2].icon = 2;
    cards[3].label = L"已掌握错题"; cards[3].val = std::to_wstring(mastered) + L" 题"; cards[3].tint = COL_AMBER_BG; cards[3].fg = COL_AMBER; cards[3].icon = 2;

    float gap = 16.0f, cw = (w - gap * 3) / 4.0f, chh = 104.0f;
    for (int i = 0; i < 4; ++i) {
        RectF c(x + i * (cw + gap), y, cw, chh);
        Shadow(g, c, 16.0f, 1);
        FillRound(g, c, 16.0f, C(COL_SURFACE));
        StrokeRound(g, c, 16.0f, COL_BORDER, 140);
        RectF tile(c.X + 18, c.Y + 30, 44, 44);
        FillRound(g, tile, 12.0f, C(cards[i].tint));
        DrawIcon(g, cards[i].icon, RectF(tile.X + 11, tile.Y + 11, 22, 22), cards[i].fg, 1.8f);
        DrawTxt(g, cards[i].val, fonts.num, COL_INK, RectF(c.X + 76, c.Y + 16, cw - 88, 40), 0, 1, false, true);
        DrawTxt(g, cards[i].label, fonts.small, COL_MUTED, RectF(c.X + 76, c.Y + 60, cw - 88, 22), 0, 1, false, true);
    }
    y += chh + 16;

    // 近 7 天 + 各科目正确率
    float lw = (w - 16.0f) * 0.58f, rw = w - 16.0f - lw, rh = 276.0f;
    RectF lc(x, y, lw, rh);
    Shadow(g, lc, 16.0f, 1);
    FillRound(g, lc, 16.0f, C(COL_SURFACE));
    StrokeRound(g, lc, 16.0f, COL_BORDER, 140);
    DrawTxt(g, L"近 7 天刷题量", fonts.h3, COL_INK, RectF(lc.X + 24, lc.Y + 16, 220, 26), 0, 1);
    DrawTxt(g, L"单位：题", fonts.tiny, COL_MUTED, RectF(lc.X + lw - 110, lc.Y + 20, 86, 20), 2, 1);

    float cx0 = lc.X + 30, cw0 = lw - 60, cy0 = lc.Y + 62, ch0 = rh - 62 - 44;
    int vals[7];
    int mx = 1;
    for (int i = 0; i < 7; ++i) { vals[i] = DayCount(6 - i); if (vals[i] > mx) mx = vals[i]; }
    mx = ((mx + 3) / 4) * 4;
    if (mx < 4) mx = 4;
    for (int gl = 0; gl <= 3; ++gl) {
        float gy = cy0 + ch0 - ch0 * (float)gl / 3.0f;
        DrawLine(g, cx0, gy, cx0 + cw0, gy, COL_BORDER, 150, 1.0f);
    }
    float slot = cw0 / 7.0f;
    for (int i = 0; i < 7; ++i) {
        float bw = 30.0f;
        if (bw > slot * 0.5f) bw = slot * 0.5f;
        float bx = cx0 + slot * i + (slot - bw) / 2.0f;
        float bh = ch0 * (float)vals[i] / mx;
        float drawH = bh;
        if (vals[i] > 0 && drawH < 10.0f) drawH = 10.0f;
        if (vals[i] > 0) {
            float gy = cy0 + ch0 - drawH;
            FillRound(g, RectF(bx, gy, bw, drawH), 6.0f, C(accent, i == 6 ? 255 : 88));
            FillRound(g, RectF(bx, gy + drawH - 6.0f, bw, 6.0f), 0.0f, C(accent, i == 6 ? 255 : 88));
        }
        DrawTxt(g, std::to_wstring(vals[i]), fonts.tinyB, i == 6 ? accent : COL_INK2, RectF(bx - 8, cy0 + ch0 - drawH - 22, bw + 16, 18), 1, 1);
        DrawTxt(g, DayLabel(6 - i), fonts.tiny, i == 6 ? COL_INK : COL_MUTED, RectF(cx0 + slot * i, cy0 + ch0 + 8, slot, 18), 1, 1);
    }
    (void)top;

    RectF rc(x + lw + 16, y, rw, rh);
    Shadow(g, rc, 16.0f, 1);
    FillRound(g, rc, 16.0f, C(COL_SURFACE));
    StrokeRound(g, rc, 16.0f, COL_BORDER, 140);
    DrawTxt(g, L"各科目正确率", fonts.h3, COL_INK, RectF(rc.X + 24, rc.Y + 16, 220, 26), 0, 1);
    float ry = rc.Y + 58;
    for (int s = 0; s < 7; ++s) {
        int done = 0, cs = 0;
        SubjectAcc(s, &done, &cs);
        float pct = done > 0 ? (float)cs / (float)done : 0.0f;
        DrawTxt(g, kSubjects[s], fonts.small, COL_INK2, RectF(rc.X + 24, ry, 100, 24), 0, 1);
        float barX = rc.X + 124, barW = rw - 124 - 74;
        unsigned barCol = pct >= 0.6f ? COL_GREEN : (pct >= 0.4f ? COL_AMBER : COL_RED);
        ProgressBar(g, RectF(barX, ry + 8, barW, 8), pct, barCol, COL_SOFT);
        DrawTxt(g, done > 0 ? Pct(cs, done) : L"—", fonts.tinyB, COL_INK2, RectF(rc.X + rw - 58, ry, 38, 24), 2, 1);
        ry += 30.5f;
    }

    y += rh + 16;

    // 错题科目分布 + 最近答题记录
    float lw2 = (w - 16.0f) * 0.42f, rw2 = w - 16.0f - lw2;
    float rrH = 372.0f;
    RectF lc2(x, y, lw2, rrH);
    Shadow(g, lc2, 16.0f, 1);
    FillRound(g, lc2, 16.0f, C(COL_SURFACE));
    StrokeRound(g, lc2, 16.0f, COL_BORDER, 140);
    DrawTxt(g, L"错题分布（待巩固）", fonts.h3, COL_INK, RectF(lc2.X + 24, lc2.Y + 16, 260, 26), 0, 1);
    int wc[7];
    int wmx = 1;
    for (int s = 0; s < 7; ++s) wc[s] = 0;
    for (size_t i = 0; i < wrongs.size(); ++i) {
        if (wrongs[i].mastered) continue;
        int qi = FindQ(wrongs[i].qid);
        if (qi < 0) continue;
        for (int s = 0; s < 7; ++s) if (bank[qi].subject == kSubjects[s]) { wc[s]++; if (wc[s] > wmx) wmx = wc[s]; }
    }
    float wy2 = lc2.Y + 60;
    for (int s = 0; s < 7; ++s) {
        DrawTxt(g, kSubjects[s], fonts.small, COL_INK2, RectF(lc2.X + 24, wy2, 100, 24), 0, 1);
        float barX = lc2.X + 124, barW = lw2 - 124 - 58;
        float pct = (float)wc[s] / (float)wmx;
        ProgressBar(g, RectF(barX, wy2 + 8, barW, 8), pct, COL_RED, COL_SOFT);
        DrawTxt(g, std::to_wstring(wc[s]), fonts.tinyB, wc[s] > 0 ? COL_RED : COL_MUTED, RectF(lc2.X + lw2 - 46, wy2, 26, 24), 2, 1);
        wy2 += 42.0f;
    }

    RectF rc2(x + lw2 + 16, y, rw2, rrH);
    Shadow(g, rc2, 16.0f, 1);
    FillRound(g, rc2, 16.0f, C(COL_SURFACE));
    StrokeRound(g, rc2, 16.0f, COL_BORDER, 140);
    DrawTxt(g, L"最近答题记录", fonts.h3, COL_INK, RectF(rc2.X + 24, rc2.Y + 16, 220, 26), 0, 1);
    float ly = rc2.Y + 58;
    int shown = 0;
    for (int i = (int)records.size() - 1; i >= 0 && shown < 7; --i) {
        const Record& r = records[i];
        int qi = FindQ(r.qid);
        if (qi < 0) continue;
        const Question& q = bank[qi];
        RectF row(rc2.X + 16, ly, rw2 - 32, 42);
        FillCircle(g, row.X + 16, row.Y + 21, 10.0f, r.correct ? COL_GREEN_BG : COL_RED_BG);
        if (r.correct) DrawCheck(g, row.X + 16, row.Y + 21, 11.0f, COL_GREEN, 255, 1.8f);
        else DrawCross(g, row.X + 16, row.Y + 21, 8.0f, COL_RED, 255, 1.8f);
        DrawTxt(g, OneLine(q.stem), fonts.small, COL_INK, RectF(row.X + 36, row.Y + 2, row.Width - 36 - 130, 20), 0, 1, false, true);
        std::wstring meta = q.subject + L" · " + FmtShort(r.ts);
        DrawTxt(g, meta, fonts.tiny, COL_MUTED, RectF(row.X + 36, row.Y + 21, row.Width - 36, 18), 0, 1, false, true);
        ly += 44.0f;
        ++shown;
    }
    if (shown == 0) {
        DrawTxt(g, L"还没有答题记录", fonts.small, COL_MUTED, RectF(rc2.X + 24, rc2.Y + 120, rw2 - 48, 24), 1, 1);
        DrawTxt(g, L"去刷题，记录会出现在这里", fonts.tiny, COL_MUTED, RectF(rc2.X + 24, rc2.Y + 148, rw2 - 48, 20), 1, 1);
    }

    y += rrH;
    contentH[PG_STATS] = (y + 8) - top;
}

// ================= 设置 =================

void App::DrawSettings(Graphics& g, RectF area, float sy) {
    float x = area.X, w = area.Width;
    float maxS = contentH[PG_SETTINGS] - area.Height;
    if (maxS < 0) maxS = 0;
    if (sy > maxS) { sy = maxS; scroll[PG_SETTINGS] = (int)sy; }
    float y = area.Y - sy;
    float top = y;

    // 1. 外观
    {
        float ch = 152.0f;
        RectF c(x, y, w, ch);
        Shadow(g, c, 16.0f, 1);
        FillRound(g, c, 16.0f, C(COL_SURFACE));
        StrokeRound(g, c, 16.0f, COL_BORDER, 140);
        DrawTxt(g, L"外观", fonts.h3, COL_INK, RectF(x + 24, y + 18, 200, 26), 0, 1);
        DrawTxt(g, L"选择墨色深浅（墨黑 / 炭灰 / 铅灰 / 银灰），按钮、高亮与图表会随之变化", fonts.small, COL_MUTED, RectF(x + 24, y + 48, w - 48, 22), 0, 1);
        float sx = x + 30;
        for (int i = 0; i < 4; ++i) {
            const AccentDef& a = AccentAt(i);
            bool sel = (settings.accent == i);
            bool hot = Hot(ACT_THEME, i);
            float ccx = sx + 20, ccy = y + 100;
            if (sel) StrokeCircle(g, ccx, ccy, 24.0f, a.main, 255, 2.2f);
            else if (hot) StrokeCircle(g, ccx, ccy, 24.0f, a.main, 110, 1.6f);
            FillCircle(g, ccx, ccy, 18.0f, a.main);
            if (sel) DrawCheck(g, ccx, ccy, 15.0f, 0xFFFFFF, 255, 2.4f);
            DrawTxt(g, a.name, fonts.tiny, sel ? COL_INK : COL_MUTED, RectF(sx - 12, y + 122, 64, 18), 1, 1);
            AddHit(RectF(sx - 4, y + 76, 68, 70), ACT_THEME, i);
            sx += 80;
        }
        y += ch + 14;
    }

    // 2. 访问口令
    {
        float ch = 208.0f;
        RectF c(x, y, w, ch);
        Shadow(g, c, 16.0f, 1);
        FillRound(g, c, 16.0f, C(COL_SURFACE));
        StrokeRound(g, c, 16.0f, COL_BORDER, 140);
        DrawTxt(g, L"访问口令", fonts.h3, COL_INK, RectF(x + 24, y + 18, 120, 26), 0, 1);
        DrawTag(g, x + 126, y + 19, settings.locked ? L"已启用" : L"未启用", settings.locked ? COL_GREEN : COL_MUTED, settings.locked ? COL_GREEN_BG : COL_SOFT);
        DrawTxt(g, L"开启后每次启动都需输入口令才能进入，只有你能用。口令仅以哈希保存在本机 data\\settings.json；忘记口令可删除该文件重置。", fonts.small, COL_MUTED, RectF(x + 24, y + 50, w - 48, 22), 0, 1, false, true);
        DrawPasswordBox(g, RectF(x + 24, y + 86, 300, 44), EK_PASS, true);
        DrawButton(g, RectF(x + 336, y + 86, 132, 44), settings.locked ? L"更新口令" : L"启用口令", 0, ACT_SET_PASS, 0);
        DrawButton(g, RectF(x + 478, y + 86, 104, 44), L"关闭口令", 1, ACT_CLEAR_PASS, 0, settings.locked);
        DrawTxt(g, L"设置新口令：在上方输入至少 4 位字符，点击“启用 / 更新口令”。关闭口令：输入当前口令后点击“关闭口令”。", fonts.tiny, COL_MUTED, RectF(x + 24, y + 142, w - 48, 20), 0, 1, false, true);
        if (!passMsg.empty()) DrawTxt(g, passMsg, fonts.small, passMsgOk ? COL_GREEN : COL_RED, RectF(x + 24, y + 170, w - 48, 22), 0, 1, false, true);
        y += ch + 14;
    }

    // 3. 数据与文件
    {
        float ch = 372.0f;
        RectF c(x, y, w, ch);
        Shadow(g, c, 16.0f, 1);
        FillRound(g, c, 16.0f, C(COL_SURFACE));
        StrokeRound(g, c, 16.0f, COL_BORDER, 140);
        DrawTxt(g, L"数据与文件", fonts.h3, COL_INK, RectF(x + 24, y + 18, 200, 26), 0, 1);
        DrawTxt(g, L"所有内容都保存在本机这个文件夹里，不联网、不上传，整个文件夹拷贝走即可备份：", fonts.small, COL_MUTED, RectF(x + 24, y + 50, w - 48, 22), 0, 1, false, true);
        RectF pr(x + 24, y + 82, w - 48, 40);
        FillRound(g, pr, 10.0f, C(COL_SOFT2));
        StrokeRound(g, pr, 10.0f, COL_BORDER, 140);
        DrawTxt(g, DataDir(), fonts.body, accentDark, RectF(pr.X + 14, pr.Y, pr.Width - 28, 40), 0, 1, false, true);

        static const wchar_t* fnames[5] = { L"bank.json", L"notes.json", L"wrongbook.json", L"progress.json", L"settings.json" };
        static const wchar_t* fdescs[5] = {
            L"题库：可自行替换或扩充题目（修改后点击“重新加载数据”）",
            L"笔记本：所有笔记内容",
            L"错题本：错题记录与掌握状态",
            L"答题记录：用于正确率、打卡与统计",
            L"设置：墨色主题与访问口令（哈希）"
        };
        float fy = y + 136;
        for (int i = 0; i < 5; ++i) {
            FillCircle(g, x + 36, fy + 12, 3.0f, accent);
            DrawTxt(g, fnames[i], fonts.smallB, COL_INK2, RectF(x + 48, fy, 130, 24), 0, 1);
            DrawTxt(g, fdescs[i], fonts.small, COL_MUTED, RectF(x + 178, fy, w - 206, 24), 0, 1, false, true);
            fy += 26.0f;
        }
        DrawButton(g, RectF(x + 24, y + 280, 168, 40), L"打开数据文件夹", 1, ACT_OPEN_DATA, 0);
        DrawButton(g, RectF(x + 204, y + 280, 136, 40), L"重新加载数据", 1, ACT_RELOAD, 0);
        if (!dataMsg.empty()) DrawTxt(g, dataMsg, fonts.small, dataMsgOk ? COL_GREEN : COL_RED, RectF(x + 356, y + 280, w - 380, 40), 0, 1, false, true);
        y += ch + 14;
    }

    // 4. 关于
    {
        std::wstring about2 = L"内置题库按考研数学（一 / 二 / 三）与 408 计算机学科专业基础综合 2023–2025 年的公开考点整理，供练习使用；题目为考点整理题而非官方原始真题，真题版权归原命题机构所有，如需逐字原题请自行替换 data\\bank.json。";
        float a2h = MeasureTxtH(g, about2, fonts.small, w - 48);
        float ch = 120.0f + a2h + 28.0f;
        RectF c(x, y, w, ch);
        Shadow(g, c, 16.0f, 1);
        FillRound(g, c, 16.0f, C(COL_SURFACE));
        StrokeRound(g, c, 16.0f, COL_BORDER, 140);
        DrawTxt(g, L"关于", fonts.h3, COL_INK, RectF(x + 24, y + 18, 200, 26), 0, 1);
        RectF logo(x + 24, y + 52, 44, 44);
        GradRound(g, logo, 12.0f, accent, accent2, 45.0f);
        DrawTxt(g, L"研", fonts.h4, 0xFFFFFF, logo, 1, 1);
        DrawTxt(g, L"侨の小窝 · 考研学习助手", fonts.h4, COL_INK, RectF(x + 80, y + 50, 420, 24), 0, 1);
        DrawTxt(g, L"版本 1.4 · Windows 桌面端 · C++ / Win32 / GDI+", fonts.small, COL_MUTED, RectF(x + 80, y + 74, 560, 22), 0, 1);
        DrawTxt(g, L"为个人备考打造的本地学习工具：刷题、错题本、笔记与学习统计。", fonts.small, COL_INK2, RectF(x + 24, y + 108, w - 48, 22), 0, 1);
        DrawTxt(g, about2, fonts.small, COL_MUTED, RectF(x + 24, y + 134, w - 48, a2h + 2), 0, 0, true);
        y += ch;
    }

    // 存储错误提示
    if (!bankErr.empty()) {
        DrawTxt(g, bankErr, fonts.small, COL_RED, RectF(x + 24, y + 12, w - 48, 22), 0, 1, false, true);
        y += 34;
    }
    contentH[PG_SETTINGS] = (y + 8) - top;
}

// ================= 登录 / 首次引导 =================

static void DrawAuthBg(Graphics& g, App* app) {
    GradRect(g, RectF(0, 0, (float)app->W, (float)app->H), 0x0B0B0B, 0x2A2A2A, 90.0f);
    FillCircle(g, app->W * 0.12f, app->H * 0.16f, 240.0f, 0xFFFFFF, 16);
    FillCircle(g, app->W * 0.88f, app->H * 0.88f, 300.0f, 0xBDBDBD, 16);
    FillCircle(g, app->W * 0.80f, app->H * 0.10f, 90.0f, 0xFFFFFF, 10);
    FillCircle(g, app->W * 0.18f, app->H * 0.92f, 120.0f, 0xFFFFFF, 8);
}

void App::DrawLogin(Graphics& g) {
    DrawAuthBg(g, this);
    float cw = 430.0f, ch = 470.0f;
    float cx = (W - cw) / 2.0f, cy = (H - ch) / 2.0f;
    RectF card(cx, cy, cw, ch);
    Shadow(g, card, 26.0f, 3);
    FillRound(g, card, 26.0f, C(0xFFFFFF));

    RectF logo(cx + cw / 2.0f - 30, cy + 40, 60, 60);
    GradRound(g, logo, 16.0f, accent, accent2, 45.0f);
    DrawTxt(g, L"研", fonts.hero, 0xFFFFFF, logo, 1, 1);
    DrawTxt(g, L"侨の小窝", fonts.h2, COL_INK, RectF(cx, cy + 114, cw, 32), 1, 1);
    DrawTxt(g, L"欢迎回来，请输入访问口令", fonts.small, COL_MUTED, RectF(cx, cy + 150, cw, 22), 1, 1);

    DrawPasswordBox(g, RectF(cx + 42, cy + 196, cw - 84, 50), EK_PASS, true);
    DrawButton(g, RectF(cx + 42, cy + 262, cw - 84, 48), L"进  入", 0, ACT_LOGIN_SUBMIT, 0);
    if (!passErr.empty()) DrawTxt(g, passErr, fonts.small, COL_RED, RectF(cx, cy + 324, cw, 22), 1, 1);
    DrawTxt(g, L"数据仅保存在本机，不联网、不上传", fonts.tiny, COL_MUTED, RectF(cx, cy + ch - 46, cw, 20), 1, 1);
}

void App::DrawFirst(Graphics& g) {
    DrawAuthBg(g, this);
    float cw = 440.0f, ch = 510.0f;
    float cx = (W - cw) / 2.0f, cy = (H - ch) / 2.0f;
    RectF card(cx, cy, cw, ch);
    Shadow(g, card, 26.0f, 3);
    FillRound(g, card, 26.0f, C(0xFFFFFF));

    RectF logo(cx + cw / 2.0f - 30, cy + 36, 60, 60);
    GradRound(g, logo, 16.0f, accent, accent2, 45.0f);
    DrawTxt(g, L"研", fonts.hero, 0xFFFFFF, logo, 1, 1);
    DrawTxt(g, L"欢迎使用侨の小窝", fonts.h2, COL_INK, RectF(cx, cy + 110, cw, 32), 1, 1);
    DrawTxt(g, L"第一次使用，先给软件加一把锁吧", fonts.small, COL_MUTED, RectF(cx, cy + 148, cw, 22), 1, 1);
    DrawTxt(g, L"设置访问口令后，只有输入正确口令才能进入软件", fonts.small, COL_MUTED, RectF(cx, cy + 172, cw, 22), 1, 1);

    DrawPasswordBox(g, RectF(cx + 46, cy + 214, cw - 92, 50), EK_FIRST, true);
    DrawButton(g, RectF(cx + 46, cy + 280, cw - 92, 48), L"设置口令并进入", 0, ACT_FIRST_SET, 0);
    if (!passErr.empty()) DrawTxt(g, passErr, fonts.small, COL_RED, RectF(cx, cy + 338, cw, 22), 1, 1);
    DrawTxt(g, L"暂不设置，直接进入 →", fonts.smallB, accent, RectF(cx + 46, cy + 386, cw - 92, 30), 1, 1);
    AddHit(RectF(cx + 46, cy + 380, cw - 92, 42), ACT_FIRST_SKIP, 0);
    DrawTxt(g, L"口令至少 4 位；也可以稍后在“设置”中开启", fonts.tiny, COL_MUTED, RectF(cx, cy + ch - 40, cw, 20), 1, 1);
}

// ================= 开机动画 =================
static float BootEaseOut(float x) {
    if (x < 0.0f) x = 0.0f;
    if (x > 1.0f) x = 1.0f;
    float y = 1.0f - x;
    return 1.0f - y * y * y;
}
static float BootEaseInOut(float x) {
    if (x < 0.0f) x = 0.0f;
    if (x > 1.0f) x = 1.0f;
    return x < 0.5f ? (2.0f * x * x) : (1.0f - 2.0f * (1.0f - x) * (1.0f - x));
}
// 取时间轴 [t0, t1] 区间内的线性进度 0..1
static float BootSpan(double t, double t0, double t1) {
    if (t <= t0) return 0.0f;
    if (t >= t1) return 1.0f;
    return (float)((t - t0) / (t1 - t0));
}

// 径向柔光（中心亮、边缘完全透明，无硬边）
static void BootGlow(Graphics& g, float cx, float cy, float r, int centerAlpha) {
    if (centerAlpha <= 0 || r <= 1.0f) return;
    GraphicsPath path;
    path.AddEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
    Gdiplus::PathGradientBrush br(&path);
    br.SetCenterColor(C(0xFFFFFF, centerAlpha));
    Color edge = C(0xFFFFFF, 0);
    int cnt = 1;
    br.SetSurroundColors(&edge, &cnt);
    g.FillPath(&br, &path);
}

// 启动画面（黑底白字，与黑白主题一致）：
//   0.1s 电源线从中心向两侧展开 → 0.35s Logo 淡入放大 → 1.25s 品牌名上浮 → 1.75s 英文副标
//   → 2.1s 标语 → 2.6s 进度条 0→100% 并轮换状态文案 → 4.95s 起整体淡出露出主界面
void App::DrawBoot(Graphics& g, double t, float alpha) {
    if (alpha <= 0.0f) return;
    if (alpha > 1.0f) alpha = 1.0f;
    const float W = (float)this->W, H = (float)this->H;
    const float cx = W * 0.5f;
    const float cy = H * 0.5f - 10.0f;          // 视觉中心略偏上
    const float logoY = cy - 92.0f;
    const float baseA = alpha;

    // 1) 深墨背景（从纯黑过渡到深灰渐变）
    GradRect(g, RectF(0, 0, W, H), 0x050505, 0x1A1A1A, 90.0f,
             (int)(255.0f * baseA + 0.5f), (int)(255.0f * baseA + 0.5f));

    // 2) 背景缓慢漂浮的柔光（黑白灰，极低透明度）
    {
        float ph = (float)t;
        float x1 = cx - 260.0f + sinf(ph * 0.40f) * 26.0f;
        float y1 = cy - 150.0f + cosf(ph * 0.33f) * 18.0f;
        float x2 = cx + 290.0f - sinf(ph * 0.34f) * 22.0f;
        float y2 = cy + 160.0f + sinf(ph * 0.29f) * 20.0f;
        BootGlow(g, x1, y1, 310.0f, (int)(17.0f * baseA));
        BootGlow(g, x2, y2, 370.0f, (int)(14.0f * baseA));
        BootGlow(g, cx + 20.0f - cosf(ph * 0.27f) * 30.0f, cy - 70.0f, 200.0f, (int)(9.0f * baseA));
    }

    // 3) 开机电源线：从中心向两侧展开的一条细白线，随后淡出
    {
        float grow = BootEaseOut(BootSpan(t, 0.08, 0.72));
        float fade = 1.0f - BootSpan(t, 0.50, 0.95);
        if (grow > 0.0f && fade > 0.0f) {
            float halfW = 260.0f * grow;
            Gdiplus::Pen line(C(0xFFFFFF, (int)(170.0f * fade * baseA)), 1.2f);
            line.SetStartCap(Gdiplus::LineCapRound);
            line.SetEndCap(Gdiplus::LineCapRound);
            g.DrawLine(&line, cx - halfW, cy, cx + halfW, cy);
            // 线中心的一点高光
            FillCircle(g, cx, cy, 2.2f + 2.0f * (1.0f - grow), 0xFFFFFF, (int)(220.0f * fade * baseA));
        }
    }

    // 4) Logo：淡入 + 轻微放大（0.86 → 1.0）
    {
        float li = BootEaseOut(BootSpan(t, 0.32, 1.25));
        if (li > 0.0f) {
            float size = 136.0f * (0.86f + 0.14f * li);
            RectF lr(cx - size * 0.5f, logoY - size * 0.5f, size, size);
            // 背后一团柔和光晕
            BootGlow(g, cx, logoY, 175.0f, (int)(30.0f * li * baseA));
            BootGlow(g, cx, logoY, 105.0f, (int)(20.0f * li * baseA));
            if (logoBmp) {
                Gdiplus::InterpolationMode oldMode = g.GetInterpolationMode();
                g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                Gdiplus::ImageAttributes ia;
                Gdiplus::ColorMatrix cm;
                memset(&cm, 0, sizeof(cm));
                cm.m[0][0] = cm.m[1][1] = cm.m[2][2] = cm.m[3][3] = 1.0f;
                cm.m[3][3] = li * baseA;
                ia.SetColorMatrix(&cm);
                g.DrawImage(logoBmp, lr, 0.0f, 0.0f, (float)logoBmp->GetWidth(), (float)logoBmp->GetHeight(),
                            Gdiplus::UnitPixel, &ia);
                g.SetInterpolationMode(oldMode);
            } else {
                GradRound(g, lr, 34.0f, 0x1F1F1F, 0x000000, 45.0f, (int)(255 * li * baseA), (int)(255 * li * baseA));
                DrawTxt(g, L"侨", fonts.hero, 0xFFFFFF, lr, 1, 1, false, false, (int)(255 * li * baseA));
            }
            // Logo 外扩的细光环
            float ring = BootSpan(t, 0.60, 1.85);
            if (ring > 0.0f && ring < 1.0f) {
                float rr = 80.0f + 52.0f * BootEaseOut(ring);
                Gdiplus::Pen rp(C(0xFFFFFF, (int)(46.0f * (1.0f - ring) * baseA)), 1.0f);
                g.DrawEllipse(&rp, cx - rr, logoY - rr, rr * 2.0f, rr * 2.0f);
            }
        }
    }

    // 5) 品牌名：上浮 12px + 淡入
    {
        float ti = BootEaseOut(BootSpan(t, 1.20, 1.95));
        if (ti > 0.0f) {
            Gdiplus::Font titleFont(fonts.family, 36.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            float ty = cy + 22.0f + (1.0f - ti) * 14.0f;
            DrawTxt(g, L"侨の小窝", &titleFont, 0xFFFFFF, RectF(cx - 240.0f, ty, 480.0f, 46.0f), 1, 1, false, false,
                    (int)(255.0f * ti * baseA));
        }
    }
    // 6) 英文副标
    {
        float si = BootEaseOut(BootSpan(t, 1.70, 2.45));
        if (si > 0.0f) {
            DrawTxt(g, L"Q I A O ' S   S T U D Y   N O O K", fonts.tiny, 0xFFFFFF,
                    RectF(cx - 240.0f, cy + 74.0f, 480.0f, 18.0f), 1, 1, false, false, (int)(150.0f * si * baseA));
        }
    }
    // 7) 标语
    {
        float gi = BootEaseOut(BootSpan(t, 2.10, 2.90));
        if (gi > 0.0f) {
            DrawTxt(g, L"考研数学（一 / 二 / 三）· 408 计算机学科专业基础综合", fonts.small, 0xFFFFFF,
                    RectF(cx - 320.0f, cy + 100.0f, 640.0f, 22.0f), 1, 1, false, false, (int)(132.0f * gi * baseA));
        }
    }

    // 8) 进度条 + 状态文案 + 百分比（进度 2.6s → 4.7s 走完）
    {
        float appear = BootEaseOut(BootSpan(t, 2.35, 2.90));
        if (appear > 0.0f) {
            const float barW = 300.0f, barH = 2.5f;
            const float bx = cx - barW * 0.5f, by = cy + 142.0f;
            float raw = BootSpan(t, 2.60, 4.70);            // 线性进度（决定状态文案所在阶段）
            float prog = BootEaseInOut(raw);                // 视觉进度（先慢后快再慢）
            int aa = (int)(appear * baseA * 255.0f + 0.5f);

            // 轨道
            FillRound(g, RectF(bx, by, barW, barH), barH * 0.5f, 0xFFFFFF, (int)(aa * 34 / 255));
            // 填充 + 前端光点
            float fw = barW * prog;
            if (fw > 0.6f) {
                FillRound(g, RectF(bx, by, fw, barH), barH * 0.5f, 0xFFFFFF, (int)(aa * 235 / 255));
                FillCircle(g, bx + fw, by + barH * 0.5f, 2.3f, 0xFFFFFF, (int)(aa * 250 / 255));
                FillCircle(g, bx + fw, by + barH * 0.5f, 6.0f, 0xFFFFFF, (int)(aa * 26 / 255));
            }

            // 左侧状态文案：随进度切换并淡入
            static const wchar_t* steps[4] = {
                L"正在整理题库与知识点", L"加载错题本与笔记", L"校准你的学习计划", L"准备就绪"
            };
            int stage = (raw < 0.34f) ? 0 : (raw < 0.68f ? 1 : (raw < 0.94f ? 2 : 3));
            // 切换文案时在每段开头约 0.05 个进度内淡入（最后一段稍早开始，保证“准备就绪”清晰可见）
            float segStart = (stage == 1) ? 0.34f : (stage == 2 ? 0.68f : (stage == 3 ? 0.94f : 0.0f));
            float segSpan = (stage == 3) ? 0.06f : 0.05f;
            float stIn = (stage == 0) ? 1.0f : BootEaseOut(BootSpan(raw, segStart, segStart + segSpan));
            if (raw > 0.0f || t >= 2.60) {
                DrawTxt(g, steps[stage], fonts.tiny, 0xFFFFFF, RectF(bx, by + 13.0f, barW * 0.8f, 16.0f), 0, 0, false, false,
                        (int)(132.0f * stIn * appear * baseA));
            }
            // 右侧百分比
            int pct = (int)(prog * 100.0f + 0.5f);
            if (pct > 100) pct = 100;
            std::wstring ps = std::to_wstring(pct) + L"%";
            DrawTxt(g, ps, fonts.tiny, 0xFFFFFF, RectF(bx, by + 13.0f, barW, 16.0f), 2, 0, false, false,
                    (int)(125.0f * appear * baseA));
        }
    }

    // 9) 底部跳过提示（出现后一直保留，淡出阶段一起消失）
    {
        float hi = BootEaseOut(BootSpan(t, 1.60, 2.40));
        if (hi > 0.0f) {
            DrawTxt(g, L"点击任意位置或按 Esc 跳过", fonts.tiny, 0xFFFFFF,
                    RectF(0.0f, H - 46.0f, W, 18.0f), 1, 1, false, false, (int)(70.0f * hi * baseA));
        }
    }
}

// ================= 总入口 =================

// 绘制总入口：开机动画期间只画启动画面；末段淡出时先画主界面再叠加半透明启动画面
void App::Draw(Graphics& g) {
    if (bootActive) {
        double t = BootElapsed();
        if (t >= BOOT_DURATION) {
            EndBoot();
        } else if (t < BOOT_DURATION - BOOT_FADE) {
            hits.clear();
            hasClip = false;
            for (int i = 0; i < EK_COUNT; ++i) editReqValid[i] = false;
            DrawBoot(g, t, 1.0f);
            return;
        } else {
            DrawMain(g);
            float a = (float)((BOOT_DURATION - t) / BOOT_FADE);
            DrawBoot(g, t, a);
            return;
        }
    }
    DrawMain(g);
}

void App::DrawMain(Graphics& g) {
    hits.clear();
    hasClip = false;
    for (int i = 0; i < EK_COUNT; ++i) editReqValid[i] = false;

    SolidBrush bg(C(COL_BG));
    g.FillRectangle(&bg, 0, 0, W, H);

    if (mode == 0) {
        DrawFirst(g);
        DrawWindowButtons(g);
        return;
    }
    if (mode == 1) {
        DrawLogin(g);
        DrawWindowButtons(g);
        return;
    }

    RectF area(CONTENT_L, CONTENT_T, (float)W - CONTENT_L - CONTENT_R, (float)H - CONTENT_T - 12.0f);
    if (area.Width < 200) area.Width = 200;
    if (area.Height < 200) area.Height = 200;

    clipRect = area;
    hasClip = true;
    g.SetClip(area);
    float sy = (float)scroll[page];
    switch (page) {
        case PG_DASH: DrawDash(g, area, sy); break;
        case PG_PRACTICE: DrawPractice(g, area, sy); break;
        case PG_WRONG: DrawWrong(g, area, sy); break;
        case PG_NOTES: DrawNotes(g, area); break;
        case PG_STATS: DrawStats(g, area, sy); break;
        case PG_SETTINGS: DrawSettings(g, area, sy); break;
        default: break;
    }
    g.ResetClip();
    hasClip = false;

    DrawSidebar(g);
    DrawTopbar(g, area);
    DrawWindowButtons(g);
}
