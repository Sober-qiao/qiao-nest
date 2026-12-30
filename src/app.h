// app.h - 应用主类声明
#pragma once
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include "store.h"
#include "theme.h"

// 侧边栏宽度（逻辑像素）：pages.cpp 绘制与 app.cpp 动画局部重绘共用
const float SIDEBAR_W = 224.0f;

// 自绘窗口按钮（右上角：最小化 / 最大化(还原) / 关闭），融入软件界面；i: 0=最小化 1=最大化 2=关闭
const float WINBTN_W = 40.0f, WINBTN_H = 32.0f, WINBTN_GAP = 2.0f, WINBTN_TOP = 25.0f, WINBTN_RIGHT = 14.0f;
const float WINBTN_TOTAL = WINBTN_W * 3.0f + WINBTN_GAP * 2.0f;   // 三个按钮总宽 124

// 开机动画：总时长约 5.6 秒，末尾 0.65 秒与主界面交叉淡出；点击 / 按 Esc 可跳过
const double BOOT_DURATION = 5.6;
const double BOOT_FADE = 0.65;
const UINT_PTR TID_BOOT = 1;

enum Page { PG_DASH = 0, PG_PRACTICE, PG_WRONG, PG_NOTES, PG_STATS, PG_SETTINGS, PG_COUNT };

enum Action {
    ACT_NONE = 0,
    ACT_NAV,            // data = page
    ACT_QUICK_START, ACT_QUICK_NOTE,
    ACT_FILTER_SUBJECT, // data = 0..7 (0=全部)
    ACT_FILTER_YEAR,    // data = 0 或 2023..2025
    ACT_FILTER_TYPE,    // data = 0..5 (0=全部)
    ACT_RESET_FILTER,
    ACT_PICK_OPTION,    // data = option idx
    ACT_SUBMIT, ACT_NEXT, ACT_PREV, ACT_SHOW_ANSWER,
    ACT_SELF_RIGHT, ACT_SELF_WRONG,
    ACT_WRONG_TOGGLE,   // data = index in wrongs
    ACT_WRONG_REDO,     // data = index in wrongs
    ACT_WRONG_MASTER,   // data = index in wrongs
    ACT_WRONG_REMOVE,   // data = index in wrongs
    ACT_JUMP_WRONG,
    ACT_NOTE_NEW, ACT_NOTE_SELECT, // data = index in notes
    ACT_NOTE_SAVE, ACT_NOTE_DELETE,
    ACT_NOTE_SUBJECT,   // data = 0..4
    ACT_EDIT,           // data = EditKind
    ACT_LOGIN_SUBMIT, ACT_FIRST_SET, ACT_FIRST_SKIP,
    ACT_THEME,          // data = 0..3
    ACT_SET_PASS, ACT_CLEAR_PASS,
    ACT_RELOAD, ACT_OPEN_DATA,
    ACT_JUMP_PRACTICE,
    ACT_WRONG_OPEN,     // data = index in wrongs（从总览跳转并展开）
    ACT_WIN_MIN, ACT_WIN_MAX, ACT_WIN_CLOSE   // 自绘窗口按钮：最小化 / 最大化(还原) / 关闭
};

extern const wchar_t* kNoteSubjects[5];

enum EditKind { EK_NONE = 0, EK_SEARCH, EK_NOTE_TITLE, EK_NOTE_BODY, EK_PASS, EK_FIRST, EK_COUNT };

struct App {
    HINSTANCE hInst;
    HWND hwnd;
    int W, H;               // 逻辑客户区（所有布局与绘制都用逻辑坐标）
    int physW, physH;       // 物理客户区像素
    float dpiScale;         // 系统 DPI 缩放（100% → 1.0，200% → 2.0）
    float scale;            // 逻辑 → 物理 的缩放（随 DPI 与窗口大小变化）
    ui::Fonts fonts;
    unsigned accent, accent2, accentSoft, accentDark;

    // 数据
    std::vector<Question> bank;
    std::vector<WrongItem> wrongs;
    std::vector<Note> notes;
    std::vector<Record> records;
    Settings settings;
    std::wstring bankErr;
    std::wstring passMsg;     // 设置页口令提示
    bool passMsgOk;
    std::wstring dataMsg;     // 设置页数据提示
    bool dataMsgOk;

    // 模式 0=首次引导 1=锁屏 2=主界面
    int mode;
    Page page;
    std::wstring passInput, passErr;

    // 开机动画（启动时先播放 bootActive，播完/跳过后进入 mode 对应界面）
    bool bootActive;
    ULONGLONG bootStart;     // 动画起始时刻（GetTickCount64，毫秒）

    // 滚动
    int scroll[PG_COUNT];
    float contentH[PG_COUNT];
    int noteScroll;

    // 刷题
    int fSubject, fYear, fType;
    std::vector<int> filtered;
    int curQ;
    std::vector<int> picked;
    bool submitted, showAns, selfDone, selfOk;

    // 错题本
    int wrongExpand;
    std::wstring searchQ;

    // 笔记
    int noteSel, noteSubject;
    bool noteDirty;
    std::wstring noteTitleTmp, noteBodyTmp;

    // 热区 / 悬停
    std::vector<ui::Hit> hits;
    int hotId, hotData, pressId, pressData;
    bool mouseDown;
    bool hasClip;
    ui::RectF clipRect;

    // 输入控件
    HWND hEdit[EK_COUNT];
    EditKind activeEdit;
    ui::RectF editReq[EK_COUNT];
    bool editReqValid[EK_COUNT];
    HFONT hFontTitle, hFontBody, hFontSearch, hFontPass;

    // 双缓冲
    HDC memDC;
    HBITMAP memBmp, memOld;
    int bmpW, bmpH;
    Gdiplus::Bitmap* logoBmp;    // 侧栏 Logo（与程序图标同图，内嵌 PNG 解码）

    App();

    // ---- 生命周期 ----
    void Init(HWND h);
    void Shutdown();
    void OnSize(int w, int h);
    void UpdateScale();
    void PlaceEdit(HWND h, const ui::RectF& r, UINT flags);
    void RebuildEditFonts();
    void OnPaint();
    void OnMouseMove(int x, int y);
    void OnLButtonDown(int x, int y);
    void OnLButtonUp(int x, int y);
    void OnMouseWheel(int delta, int x, int y);
    void OnKey(int vk);
    void OnMouseLeave();
    void OnAppActivate(bool active);

    // ---- 开机动画（pages.cpp 绘制 / app.cpp 计时）----
    void StartBoot();
    void EndBoot();
    void SkipBoot();
    void OnBootTick();
    double BootElapsed() const;

    // ---- 数据 ----
    void LoadAll();
    void ApplyAccent();
    void SaveAllProgress();
    int FindQ(const std::wstring& qid) const;
    int WrongIndexOf(const std::wstring& qid) const;
    void AddWrong(const std::wstring& qid);
    int TodayCount() const;
    int TodayCorrect() const;
    int TotalCorrect() const;
    int WrongPending() const;
    int Streak() const;
    int SubjectTotal(int si) const;
    int SubjectDone(int si) const;
    void SubjectAcc(int si, int* done, int* correct) const;
    int DayCount(int dayOffset) const; // 0=今天, 1=昨天...
    std::wstring DayLabel(int dayOffset) const; // MM-DD

    // ---- 刷题 ----
    void ApplyFilters();
    void ResetQuestion();
    void StartQuestion(int fi);
    const Question* CurQ() const;
    void PickOption(int idx);
    bool IsCorrectPick(const Question& q) const;
    void Submit();
    void SelfEval(bool ok);
    void RecordAnswer(bool ok);
    void NextQ(int d);
    void JumpToQuestion(const std::wstring& qid);

    // ---- 错题本 ----
    void BuildWrongList(std::vector<int>& out) const;
    void ToggleMaster(int wi);
    void RemoveWrong(int wi);

    // ---- 笔记 ----
    void CommitEdit();
    void SelectNote(int i);
    void NewNote();
    void SaveNote(bool silent);
    void DeleteNote();

    // ---- 输入控件 ----
    void CreateEdits();
    void ActivateEdit(EditKind k);
    void DeactivateEdit();
    void SyncEditPos();
    void OnEditChange(EditKind k);
    void OnEditEnter();
    void SetEditText(EditKind k, const std::wstring& s);
    std::wstring GetEditText(EditKind k);

    // ---- 登录 / 引导 ----
    void SubmitLogin();
    void SubmitFirst(bool skip);

    // ---- 交互 ----
    int HitTest(float x, float y) const;
    void AddHit(const ui::RectF& r, int id, int data = 0);
    ui::RectF WinBtnRect(int i) const;                  // 第 i 个窗口按钮的逻辑矩形
    int WinButtonIndexAt(float lx, float ly) const;     // 命中窗口按钮则返回 0/1/2，否则 -1
    bool IsMaximized() const;
    bool Hot(int id, int data = 0) const { return hotId == id && hotData == data; }
    void Click(int id, int data);
    void SetPage(Page p);
    void GoScroll(int page, int delta);
    void OpenDataFolder();

    // ---- 绘制入口（pages.cpp）----
    void Draw(Gdiplus::Graphics& g);
    void DrawMain(Gdiplus::Graphics& g);                              // 正常界面（引导 / 锁屏 / 主界面）
    void DrawBoot(Gdiplus::Graphics& g, double t, float alpha);       // 开机动画，t 秒；alpha 为整层透明度（淡出用）
    void LoadLogo();        // 从内嵌资源加载侧栏 Logo
    void DrawSidebarContent(Gdiplus::Graphics& g);
    void DrawSidebar(Gdiplus::Graphics& g);
    void DrawTopbar(Gdiplus::Graphics& g, ui::RectF area);
    void DrawDash(Gdiplus::Graphics& g, ui::RectF area, float sy);
    void DrawPractice(Gdiplus::Graphics& g, ui::RectF area, float sy);
    void DrawWrong(Gdiplus::Graphics& g, ui::RectF area, float sy);
    void DrawNotes(Gdiplus::Graphics& g, ui::RectF area);
    void DrawStats(Gdiplus::Graphics& g, ui::RectF area, float sy);
    void DrawSettings(Gdiplus::Graphics& g, ui::RectF area, float sy);
    void DrawLogin(Gdiplus::Graphics& g);
    void DrawFirst(Gdiplus::Graphics& g);
    void DrawWindowButtons(Gdiplus::Graphics& g);   // 右上角自绘的最小化 / 最大化 / 关闭

    // ---- 绘制小组件（pages.cpp）----
    void DrawIcon(Gdiplus::Graphics& g, int kind, ui::RectF r, unsigned rgb, float sw = 1.8f, int alpha = 255);
    void DrawChip(Gdiplus::Graphics& g, float x, float y, const std::wstring& text, bool active, int id, int data, bool onCard = true);
    float ChipW(Gdiplus::Graphics& g, const std::wstring& text);
    void DrawButton(Gdiplus::Graphics& g, ui::RectF r, const std::wstring& text, int style, int id, int data, bool enabled = true);
    // style: 0=primary 1=ghost 2=green 3=red 4=white(在渐变上)
    void DrawTag(Gdiplus::Graphics& g, float x, float y, const std::wstring& text, unsigned fg, unsigned bg, float* outW = NULL);
    void DrawEmpty(Gdiplus::Graphics& g, ui::RectF r, const std::wstring& title, const std::wstring& sub);
    void DrawPasswordBox(Gdiplus::Graphics& g, ui::RectF r, EditKind k, bool dots);
};
