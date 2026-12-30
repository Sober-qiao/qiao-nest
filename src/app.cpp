// app.cpp - 应用逻辑：数据、事件、状态流转（不涉及页面绘制）
#include "app.h"
#include "resource.h"
#include <algorithm>
#include <cstdio>
#include <shellapi.h>
#include <commctrl.h>

const wchar_t* kNoteSubjects[5] = { L"通用", L"数学一", L"数学二", L"数学三", L"408" };

static HFONT MakeUIFont(int px, bool bold) {
    return CreateFontW(-px, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");
}

static long long NoonOf(long long ts) {
    struct tm t = LocalTm(ts);
    t.tm_hour = 12; t.tm_min = 0; t.tm_sec = 0;
    return (long long)mktime(&t);
}

static long long PrevDayNoon(long long noon) {
    struct tm p = LocalTm(noon);
    p.tm_mday -= 1;
    p.tm_hour = 12; p.tm_min = 0; p.tm_sec = 0;
    return (long long)mktime(&p);
}

static LRESULT CALLBACK EditSubProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    App* app = (App*)ref;
    if (m == WM_KEYDOWN) {
        bool single = (GetWindowLongW(h, GWL_STYLE) & ES_MULTILINE) == 0;
        if (w == VK_RETURN && single) {
            app->OnEditEnter();
            return 0;
        }
        if (w == VK_ESCAPE) {
            app->DeactivateEdit();
            SetFocus(app->hwnd);
            InvalidateRect(app->hwnd, NULL, FALSE);
            return 0;
        }
    }
    if (m == WM_CHAR && w == VK_RETURN) {
        bool single = (GetWindowLongW(h, GWL_STYLE) & ES_MULTILINE) == 0;
        if (single) return 0;
    }
    return DefSubclassProc(h, m, w, l);
}

App::App() {
    hInst = NULL; hwnd = NULL; W = 1360; H = 860;
    physW = 1360; physH = 860; dpiScale = 1.0f; scale = 1.0f;
    accent = 0x161616; accent2 = 0x3C3C3C; accentSoft = 0xECECEC; accentDark = 0x000000;
    mode = 2; page = PG_DASH;
    for (int i = 0; i < PG_COUNT; ++i) { scroll[i] = 0; contentH[i] = 0; }
    noteScroll = 0;
    fSubject = 0; fYear = 0; fType = 0; curQ = 0;
    submitted = showAns = selfDone = selfOk = false;
    wrongExpand = -1;
    noteSel = -1; noteSubject = 0; noteDirty = false;
    hotId = pressId = 0; hotData = pressData = 0; mouseDown = false;
    hasClip = false; clipRect = ui::RectF(0, 0, 0, 0);
    for (int i = 0; i < EK_COUNT; ++i) { hEdit[i] = NULL; editReqValid[i] = false; editReq[i] = ui::RectF(0, 0, 0, 0); }
    activeEdit = EK_NONE;
    hFontTitle = hFontBody = hFontSearch = hFontPass = NULL;
    memDC = NULL; memBmp = NULL; memOld = NULL; bmpW = 0; bmpH = 0;
    logoBmp = NULL;
    passMsgOk = true; dataMsgOk = true;
    bootActive = false; bootStart = 0;
}

// 从内嵌资源加载侧栏 Logo（与程序图标同一张图，透明底 PNG，由 GDI+ 解码）
void App::LoadLogo() {
    if (logoBmp) { delete logoBmp; logoBmp = NULL; }
    if (!hInst) return;
    HRSRC hr = FindResourceW(hInst, MAKEINTRESOURCEW(IDR_LOGO), RT_RCDATA);
    if (!hr) return;
    DWORD sz = SizeofResource(hInst, hr);
    HGLOBAL hg = LoadResource(hInst, hr);
    if (!hg || sz == 0) return;
    const void* p = LockResource(hg);
    if (!p) return;
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, sz);
    if (!mem) return;
    void* dst = GlobalLock(mem);
    if (!dst) { GlobalFree(mem); return; }
    memcpy(dst, p, sz);
    GlobalUnlock(mem);
    IStream* st = NULL;
    if (CreateStreamOnHGlobal(mem, TRUE, &st) == S_OK && st) {
        logoBmp = Gdiplus::Bitmap::FromStream(st, FALSE);
        if (logoBmp && logoBmp->GetLastStatus() != Gdiplus::Ok) { delete logoBmp; logoBmp = NULL; }
        st->Release();   // 位图持有流引用，流随位图一起释放
    } else {
        GlobalFree(mem);
    }
}

void App::ApplyAccent() {
    const ui::AccentDef& a = ui::AccentAt(settings.accent);
    accent = a.main; accent2 = a.second; accentSoft = a.soft; accentDark = a.dark;
}

void App::LoadAll() {
    bankErr.clear();
    LoadBank(bank, bankErr);
    LoadWrongs(wrongs);
    LoadNotes(notes);
    LoadRecords(records);
    settings = Settings();
    LoadSettings(settings);
    ApplyAccent();
    // 清理题库中已不存在的错题
    for (int i = (int)wrongs.size() - 1; i >= 0; --i) {
        if (FindQ(wrongs[i].qid) < 0) wrongs.erase(wrongs.begin() + i);
    }
    if (wrongExpand >= (int)wrongs.size()) wrongExpand = -1;
    if (noteSel >= (int)notes.size()) noteSel = notes.empty() ? -1 : (int)notes.size() - 1;
    ApplyFilters();
}

void App::Init(HWND h) {
    hwnd = h;
    // 系统 DPI 缩放：100% → 1.0，125% → 1.25，150% → 1.5，200% → 2.0
    HDC sdc = GetDC(NULL);
    int dpiX = GetDeviceCaps(sdc, LOGPIXELSX);
    ReleaseDC(NULL, sdc);
    dpiScale = dpiX > 0 ? (float)dpiX / 96.0f : 1.0f;
    if (dpiScale < 1.0f) dpiScale = 1.0f;
    if (dpiScale > 4.0f) dpiScale = 4.0f;

    RECT rc;
    GetClientRect(hwnd, &rc);
    physW = rc.right - rc.left;
    physH = rc.bottom - rc.top;
    if (physW < 200) physW = (int)(1360.0f * dpiScale + 0.5f);
    if (physH < 200) physH = (int)(860.0f * dpiScale + 0.5f);
    scale = dpiScale;
    UpdateScale();
    fonts.Init();
    LoadLogo();
    LoadAll();
    CreateEdits();
    if (!settings.initialised) mode = 0;
    else if (settings.locked) mode = 1;
    else mode = 2;
    passInput.clear(); passErr.clear();
    if (mode == 2 && !notes.empty()) {
        // 默认选中最近更新的笔记
        int best = 0;
        for (int i = 1; i < (int)notes.size(); ++i) if (notes[i].updated > notes[best].updated) best = i;
        SelectNote(best);
    }
    StartBoot();
}

// ---------------- 开机动画 ----------------
double App::BootElapsed() const {
    ULONGLONG now = GetTickCount64();
    if (now < bootStart) return 0.0;
    return (double)(now - bootStart) / 1000.0;
}

void App::StartBoot() {
    bootActive = true;
    bootStart = GetTickCount64();
    if (hwnd) SetTimer(hwnd, TID_BOOT, 15, NULL);   // 约 66 fps
}

void App::EndBoot() {
    if (!bootActive) return;
    bootActive = false;
    if (hwnd) {
        KillTimer(hwnd, TID_BOOT);
        InvalidateRect(hwnd, NULL, FALSE);
    }
}

void App::SkipBoot() {
    EndBoot();
}

void App::OnBootTick() {
    if (!bootActive) {
        if (hwnd) KillTimer(hwnd, TID_BOOT);
        return;
    }
    if (BootElapsed() >= BOOT_DURATION) {
        EndBoot();
        return;
    }
    if (hwnd) InvalidateRect(hwnd, NULL, FALSE);
}

void App::Shutdown() {
    if (page == PG_NOTES && noteSel >= 0 && noteDirty) SaveNote(true);
    DeactivateEdit();
    for (int i = 0; i < EK_COUNT; ++i) {
        if (hEdit[i]) { DestroyWindow(hEdit[i]); hEdit[i] = NULL; }
    }
    if (hFontTitle) DeleteObject(hFontTitle);
    if (hFontBody) DeleteObject(hFontBody);
    if (hFontSearch) DeleteObject(hFontSearch);
    if (hFontPass) DeleteObject(hFontPass);
    hFontTitle = hFontBody = hFontSearch = hFontPass = NULL;
    if (memDC) { SelectObject(memDC, memOld); DeleteObject(memBmp); DeleteDC(memDC); }
    memDC = NULL; memBmp = NULL; memOld = NULL;
    if (logoBmp) { delete logoBmp; logoBmp = NULL; }
    fonts.Free();
}

void App::OnSize(int w, int h) {
    if (w < 10 || h < 10) return;
    physW = w; physH = h;
    float old = scale;
    UpdateScale();
    if (std::fabs(old - scale) > 0.002f) RebuildEditFonts();
    SyncEditPos();
    InvalidateRect(hwnd, NULL, FALSE);
}

// 根据物理客户区计算缩放：至少等于系统 DPI 缩放；窗口拉大时整体等比放大（字号、间距一起变大）
void App::UpdateScale() {
    // 设计基准 1180x740（逻辑像素）：窗口等于基准时缩放 = 系统 DPI；
    // 窗口比基准大时整体等比放大（字、间距、圆角一起变大），窗口更小时锁在 DPI 缩放。
    const float BW = 1180.0f, BH = 740.0f;
    float s = (float)physW / BW;
    float sy = (float)physH / BH;
    if (sy < s) s = sy;
    if (s < dpiScale) s = dpiScale;
    if (s < 0.5f) s = 0.5f;
    scale = s;
    W = (int)((float)physW / s + 0.5f);
    H = (int)((float)physH / s + 0.5f);
    if (W < 200) W = 200;
    if (H < 200) H = 200;
}

// 原生 EDIT 子控件按物理像素摆放
void App::PlaceEdit(HWND h, const ui::RectF& r, UINT flags) {
    if (!h) return;
    int x = (int)(r.X * scale + 0.5f);
    int y = (int)(r.Y * scale + 0.5f);
    int w = (int)(r.Width * scale + 0.5f);
    int hh = (int)(r.Height * scale + 0.5f);
    if (w < 10) w = 10;
    if (hh < 10) hh = 10;
    SetWindowPos(h, HWND_TOP, x, y, w, hh, flags);
}

// 输入框的 GDI 字体按缩放重建（原生控件不会跟随 GDI+ 的变换）
void App::RebuildEditFonts() {
    HFONT fTitle = MakeUIFont((int)(20.0f * scale + 0.5f), true);
    HFONT fBody = MakeUIFont((int)(15.0f * scale + 0.5f), false);
    HFONT fSearch = MakeUIFont((int)(13.0f * scale + 0.5f), false);
    HFONT fPass = MakeUIFont((int)(15.0f * scale + 0.5f), false);
    EditKind kinds[5] = { EK_SEARCH, EK_NOTE_TITLE, EK_NOTE_BODY, EK_PASS, EK_FIRST };
    HFONT fnt[5] = { fSearch, fTitle, fBody, fPass, fPass };
    for (int i = 0; i < 5; ++i) {
        if (hEdit[kinds[i]]) SendMessageW(hEdit[kinds[i]], WM_SETFONT, (WPARAM)fnt[i], TRUE);
    }
    if (hFontTitle) DeleteObject(hFontTitle);
    if (hFontBody) DeleteObject(hFontBody);
    if (hFontSearch) DeleteObject(hFontSearch);
    if (hFontPass) DeleteObject(hFontPass);
    hFontTitle = fTitle; hFontBody = fBody; hFontSearch = fSearch; hFontPass = fPass;
}

// ---------------- 数据辅助 ----------------
int App::FindQ(const std::wstring& qid) const {
    for (int i = 0; i < (int)bank.size(); ++i) if (bank[i].id == qid) return i;
    return -1;
}

int App::WrongIndexOf(const std::wstring& qid) const {
    for (int i = 0; i < (int)wrongs.size(); ++i) if (wrongs[i].qid == qid) return i;
    return -1;
}

void App::AddWrong(const std::wstring& qid) {
    int wi = WrongIndexOf(qid);
    if (wi >= 0) {
        wrongs[wi].wrongCount++;
        wrongs[wi].lastWrong = NowTs();
        wrongs[wi].mastered = false;
    } else {
        WrongItem w;
        w.qid = qid; w.wrongCount = 1; w.lastWrong = NowTs(); w.mastered = false;
        wrongs.push_back(w);
    }
    SaveWrongs(wrongs);
}

int App::TodayCount() const {
    std::wstring t = TodayKey();
    int c = 0;
    for (size_t i = 0; i < records.size(); ++i) if (DateKey(records[i].ts) == t) ++c;
    return c;
}

int App::TodayCorrect() const {
    std::wstring t = TodayKey();
    int c = 0;
    for (size_t i = 0; i < records.size(); ++i) if (records[i].correct && DateKey(records[i].ts) == t) ++c;
    return c;
}

int App::TotalCorrect() const {
    int c = 0;
    for (size_t i = 0; i < records.size(); ++i) if (records[i].correct) ++c;
    return c;
}

int App::WrongPending() const {
    int c = 0;
    for (size_t i = 0; i < wrongs.size(); ++i) if (!wrongs[i].mastered) ++c;
    return c;
}

int App::Streak() const {
    if (records.empty()) return 0;
    std::vector<std::wstring> days;
    for (size_t i = 0; i < records.size(); ++i) {
        std::wstring k = DateKey(records[i].ts);
        if (std::find(days.begin(), days.end(), k) == days.end()) days.push_back(k);
    }
    long long cur = NoonOf(NowTs());
    int streak = 0;
    bool skipToday = true;
    for (int guard = 0; guard < 4000; ++guard) {
        std::wstring k = DateKey(cur);
        if (std::find(days.begin(), days.end(), k) != days.end()) {
            ++streak;
            skipToday = false;
        } else {
            if (skipToday) skipToday = false;
            else break;
        }
        cur = PrevDayNoon(cur);
    }
    return streak;
}

int App::SubjectTotal(int si) const {
    if (si < 0 || si >= kSubjectCount) return 0;
    int c = 0;
    for (size_t i = 0; i < bank.size(); ++i) if (bank[i].subject == kSubjects[si]) ++c;
    return c;
}

void App::SubjectAcc(int si, int* done, int* correct) const {
    if (done) *done = 0;
    if (correct) *correct = 0;
    if (si < 0 || si >= kSubjectCount) return;
    std::vector<std::wstring> seen;
    int d = 0, c = 0;
    for (size_t i = 0; i < records.size(); ++i) {
        int qi = FindQ(records[i].qid);
        if (qi < 0) continue;
        if (bank[qi].subject != kSubjects[si]) continue;
        if (std::find(seen.begin(), seen.end(), records[i].qid) == seen.end()) {
            seen.push_back(records[i].qid);
            ++d;
        }
        if (records[i].correct) ++c;
    }
    if (done) *done = d;
    if (correct) *correct = c;
}

int App::SubjectDone(int si) const {
    int d = 0, c = 0;
    SubjectAcc(si, &d, &c);
    return d;
}

int App::DayCount(int dayOffset) const {
    long long cur = NoonOf(NowTs());
    for (int i = 0; i < dayOffset; ++i) cur = PrevDayNoon(cur);
    std::wstring k = DateKey(cur);
    int c = 0;
    for (size_t i = 0; i < records.size(); ++i) if (DateKey(records[i].ts) == k) ++c;
    return c;
}

std::wstring App::DayLabel(int dayOffset) const {
    long long cur = NoonOf(NowTs());
    for (int i = 0; i < dayOffset; ++i) cur = PrevDayNoon(cur);
    std::wstring k = DateKey(cur); // YYYY-MM-DD
    if (k.size() >= 10) return k.substr(5, 5);
    return k;
}

// ---------------- 刷题 ----------------
void App::ResetQuestion() {
    picked.clear();
    submitted = false;
    showAns = false;
    selfDone = false;
    selfOk = false;
}

void App::ApplyFilters() {
    filtered.clear();
    for (int i = 0; i < (int)bank.size(); ++i) {
        const Question& q = bank[i];
        if (fSubject > 0 && q.subject != kSubjects[fSubject - 1]) continue;
        if (fYear != 0 && q.year != fYear) continue;
        if (fType > 0 && q.type != kTypes[fType - 1]) continue;
        filtered.push_back(i);
    }
    curQ = 0;
    ResetQuestion();
    scroll[PG_PRACTICE] = 0;
}

const Question* App::CurQ() const {
    if (filtered.empty()) return NULL;
    if (curQ < 0) return NULL;
    if (curQ >= (int)filtered.size()) return NULL;
    return &bank[filtered[curQ]];
}

void App::StartQuestion(int fi) {
    if (filtered.empty()) return;
    curQ = ClampI(fi, 0, (int)filtered.size() - 1);
    ResetQuestion();
    scroll[PG_PRACTICE] = 0;
}

void App::PickOption(int idx) {
    const Question* q = CurQ();
    if (!q) return;
    if (IsSubjType(q->type)) return;
    if (submitted) return;
    if (idx < 0 || idx >= (int)q->options.size()) return;
    if (q->type == L"多选") {
        std::vector<int>::iterator it = std::find(picked.begin(), picked.end(), idx);
        if (it != picked.end()) picked.erase(it);
        else picked.push_back(idx);
        std::sort(picked.begin(), picked.end());
    } else {
        picked.clear();
        picked.push_back(idx);
    }
}

bool App::IsCorrectPick(const Question& q) const {
    if (q.type == L"多选") {
        std::wstring s;
        for (size_t i = 0; i < picked.size(); ++i) s += (wchar_t)(L'A' + picked[i]);
        std::sort(s.begin(), s.end());
        std::wstring a = q.answer;
        std::sort(a.begin(), a.end());
        return !s.empty() && s == a;
    }
    if (picked.empty()) return false;
    if (q.answer.empty()) return false;
    return q.answer[0] == (wchar_t)(L'A' + picked[0]);
}

void App::RecordAnswer(bool ok) {
    const Question* q = CurQ();
    if (!q) return;
    Record r;
    r.qid = q->id; r.correct = ok; r.ts = NowTs();
    records.push_back(r);
    SaveRecords(records);
    if (!ok) AddWrong(q->id);
}

void App::Submit() {
    const Question* q = CurQ();
    if (!q) return;
    if (IsSubjType(q->type)) {
        if (!showAns) showAns = true;
        return;
    }
    if (submitted || picked.empty()) return;
    submitted = true;
    RecordAnswer(IsCorrectPick(*q));
}

void App::SelfEval(bool ok) {
    const Question* q = CurQ();
    if (!q || !IsSubjType(q->type)) return;
    if (!showAns || selfDone) return;
    selfDone = true;
    selfOk = ok;
    RecordAnswer(ok);
}

void App::NextQ(int d) {
    if (filtered.empty()) return;
    int n = curQ + d;
    if (n < 0 || n >= (int)filtered.size()) return;
    curQ = n;
    ResetQuestion();
    scroll[PG_PRACTICE] = 0;
}

void App::JumpToQuestion(const std::wstring& qid) {
    int qi = FindQ(qid);
    if (qi < 0) return;
    fSubject = 0; fYear = 0; fType = 0;
    ApplyFilters();
    for (int i = 0; i < (int)filtered.size(); ++i) {
        if (filtered[i] == qi) { curQ = i; break; }
    }
    ResetQuestion();
    scroll[PG_PRACTICE] = 0;
    SetPage(PG_PRACTICE);
}

// ---------------- 错题本 ----------------
void App::BuildWrongList(std::vector<int>& out) const {
    out.clear();
    std::wstring s = TrimW(searchQ);
    for (int i = 0; i < (int)wrongs.size(); ++i) {
        int qi = FindQ(wrongs[i].qid);
        if (qi < 0) continue;
        if (!s.empty()) {
            const Question& q = bank[qi];
            if (!ContainsNoCase(q.stem, s) && !ContainsNoCase(q.subject, s) && !ContainsNoCase(q.tag, s) && !ContainsNoCase(q.year ? std::to_wstring(q.year) : L"", s)) continue;
        }
        out.push_back(i);
    }
    std::sort(out.begin(), out.end(), [this](int a, int b) {
        if (wrongs[a].mastered != wrongs[b].mastered) return wrongs[a].mastered < wrongs[b].mastered;
        return wrongs[a].lastWrong > wrongs[b].lastWrong;
    });
}

void App::ToggleMaster(int wi) {
    if (wi < 0 || wi >= (int)wrongs.size()) return;
    wrongs[wi].mastered = !wrongs[wi].mastered;
    SaveWrongs(wrongs);
}

void App::RemoveWrong(int wi) {
    if (wi < 0 || wi >= (int)wrongs.size()) return;
    wrongs.erase(wrongs.begin() + wi);
    if (wrongExpand == wi) wrongExpand = -1;
    else if (wrongExpand > wi) wrongExpand--;
    SaveWrongs(wrongs);
}

// ---------------- 笔记 ----------------
void App::SelectNote(int i) {
    if (i < 0 || i >= (int)notes.size()) return;
    if (noteSel >= 0 && noteDirty) SaveNote(true);
    DeactivateEdit();
    noteSel = i;
    noteTitleTmp = notes[i].title;
    noteBodyTmp = notes[i].content;
    noteSubject = 0;
    for (int k = 0; k < 5; ++k) if (notes[i].subject == kNoteSubjects[k]) noteSubject = k;
    noteDirty = false;
}

void App::NewNote() {
    if (noteSel >= 0 && noteDirty) SaveNote(true);
    DeactivateEdit();
    Note n;
    char buf[64];
    sprintf(buf, "n%ld_%d", (long)(NowTs() % 1000000000LL), (int)notes.size() + 1);
    n.id = U2W(buf);
    n.title = L"";
    n.content = L"";
    n.subject = L"通用";
    n.created = NowTs();
    n.updated = n.created;
    notes.insert(notes.begin(), n);
    noteSel = 0;
    noteTitleTmp.clear();
    noteBodyTmp.clear();
    noteSubject = 0;
    noteDirty = false;
    noteScroll = 0;
    SaveNotes(notes);
}

void App::SaveNote(bool silent) {
    if (noteSel < 0 || noteSel >= (int)notes.size()) return;
    Note& n = notes[noteSel];
    std::wstring t = TrimW(noteTitleTmp);
    if (t.empty()) t = L"未命名笔记";
    std::wstring subj = kNoteSubjects[ClampI(noteSubject, 0, 4)];
    if (n.title == t && n.content == noteBodyTmp && n.subject == subj && !noteDirty) {
        noteDirty = false;
        return;
    }
    n.title = t;
    n.content = noteBodyTmp;
    n.subject = subj;
    n.updated = NowTs();
    if (n.created == 0) n.created = n.updated;
    noteTitleTmp = t;
    noteDirty = false;
    SaveNotes(notes);
    if (!silent) dataMsg.clear();
    (void)silent;
}

void App::DeleteNote() {
    if (noteSel < 0 || noteSel >= (int)notes.size()) return;
    DeactivateEdit();
    notes.erase(notes.begin() + noteSel);
    noteDirty = false;
    SaveNotes(notes);
    if (notes.empty()) {
        noteSel = -1;
        noteTitleTmp.clear();
        noteBodyTmp.clear();
    } else {
        int ns = noteSel;
        noteSel = -1;
        if (ns >= (int)notes.size()) ns = (int)notes.size() - 1;
        SelectNote(ns);
    }
}

// ---------------- 输入控件 ----------------
void App::CreateEdits() {
    RebuildEditFonts();

    struct Ed { EditKind k; DWORD style; HFONT f; int id; };
    Ed defs[5] = {
        { EK_SEARCH,     WS_CHILD | ES_LEFT | ES_AUTOHSCROLL, hFontSearch, 2001 },
        { EK_NOTE_TITLE, WS_CHILD | ES_LEFT | ES_AUTOHSCROLL, hFontTitle,  2002 },
        { EK_NOTE_BODY,  WS_CHILD | ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL, hFontBody, 2003 },
        { EK_PASS,       WS_CHILD | ES_LEFT | ES_PASSWORD | ES_AUTOHSCROLL, hFontPass, 2004 },
        { EK_FIRST,      WS_CHILD | ES_LEFT | ES_PASSWORD | ES_AUTOHSCROLL, hFontPass, 2005 }
    };
    for (int i = 0; i < 5; ++i) {
        HWND h = CreateWindowExW(0, L"EDIT", L"", defs[i].style, 0, 0, 20, 20, hwnd, (HMENU)(INT_PTR)defs[i].id, hInst, NULL);
        if (!h) continue;
        SendMessageW(h, WM_SETFONT, (WPARAM)defs[i].f, TRUE);
        SendMessageW(h, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(0, 0));
        SetWindowSubclass(h, EditSubProc, (UINT_PTR)defs[i].id, (DWORD_PTR)this);
        hEdit[defs[i].k] = h;
    }
}

std::wstring App::GetEditText(EditKind k) {
    if (k <= EK_NONE || k >= EK_COUNT) return L"";
    HWND h = hEdit[k];
    if (!h) return L"";
    int n = GetWindowTextLengthW(h);
    if (n <= 0) return L"";
    std::vector<wchar_t> buf((size_t)n + 2, 0);
    GetWindowTextW(h, &buf[0], n + 1);
    return std::wstring(&buf[0]);
}

void App::SetEditText(EditKind k, const std::wstring& s) {
    if (k <= EK_NONE || k >= EK_COUNT) return;
    if (hEdit[k]) SetWindowTextW(hEdit[k], s.c_str());
}

void App::CommitEdit() {
    if (activeEdit == EK_NONE) return;
    std::wstring t = GetEditText(activeEdit);
    switch (activeEdit) {
        case EK_SEARCH: searchQ = t; break;
        case EK_NOTE_TITLE: if (noteTitleTmp != t) { noteTitleTmp = t; noteDirty = true; } break;
        case EK_NOTE_BODY: if (noteBodyTmp != t) { noteBodyTmp = t; noteDirty = true; } break;
        case EK_PASS: case EK_FIRST: passInput = t; break;
        default: break;
    }
}

void App::DeactivateEdit() {
    if (activeEdit == EK_NONE) return;
    CommitEdit();
    HWND h = hEdit[activeEdit];
    EditKind k = activeEdit;
    activeEdit = EK_NONE;
    if (h) {
        if (GetFocus() == h) SetFocus(hwnd);
        ShowWindow(h, SW_HIDE);
    }
    editReqValid[k] = false;
}

void App::ActivateEdit(EditKind k) {
    if (k <= EK_NONE || k >= EK_COUNT) return;
    if (activeEdit == k) return;
    if (!hEdit[k]) return;
    if (activeEdit != EK_NONE) {
        CommitEdit();
        ShowWindow(hEdit[activeEdit], SW_HIDE);
        editReqValid[activeEdit] = false;
    }
    activeEdit = k;
    std::wstring txt;
    switch (k) {
        case EK_SEARCH: txt = searchQ; break;
        case EK_NOTE_TITLE: txt = noteTitleTmp; break;
        case EK_NOTE_BODY: txt = noteBodyTmp; break;
        case EK_PASS: case EK_FIRST: txt = passInput; break;
        default: break;
    }
    HWND h = hEdit[k];
    SetWindowTextW(h, txt.c_str());
    ui::RectF r = editReq[k];
    PlaceEdit(h, r, SWP_SHOWWINDOW);
    SetFocus(h);
    SendMessageW(h, EM_SETSEL, (WPARAM)txt.size(), (LPARAM)txt.size());
}

void App::OnEditChange(EditKind k) {
    if (k != activeEdit) return;
    std::wstring t = GetEditText(k);
    switch (k) {
        case EK_SEARCH: searchQ = t; break;
        case EK_NOTE_TITLE: if (noteTitleTmp != t) { noteTitleTmp = t; noteDirty = true; } break;
        case EK_NOTE_BODY: if (noteBodyTmp != t) { noteBodyTmp = t; noteDirty = true; } break;
        case EK_PASS: case EK_FIRST:
            passInput = t;
            break;
        default: break;
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

void App::OnEditEnter() {
    if (activeEdit == EK_PASS) {
        if (mode == 1) SubmitLogin();
        else if (mode == 2) { DeactivateEdit(); InvalidateRect(hwnd, NULL, FALSE); }
    } else if (activeEdit == EK_FIRST) {
        if (mode == 0) SubmitFirst(false);
    } else if (activeEdit == EK_NOTE_TITLE) {
        CommitEdit();
        SaveNote(false);
        DeactivateEdit();
        InvalidateRect(hwnd, NULL, FALSE);
    } else if (activeEdit == EK_SEARCH) {
        DeactivateEdit();
        InvalidateRect(hwnd, NULL, FALSE);
    }
}

void App::SyncEditPos() {
    if (activeEdit == EK_NONE) return;
    if (!editReqValid[activeEdit]) {
        ShowWindow(hEdit[activeEdit], SW_HIDE);
        activeEdit = EK_NONE;
        return;
    }
    ui::RectF r = editReq[activeEdit];
    PlaceEdit(hEdit[activeEdit], r, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(hEdit[activeEdit], NULL, TRUE);
}

// ---------------- 登录 / 首次引导 ----------------
void App::SubmitLogin() {
    CommitEdit();
    if (settings.locked && HashPass(passInput) == settings.passHash) {
        mode = 2;
        passInput.clear();
        passErr.clear();
        DeactivateEdit();
        SetEditText(EK_PASS, L"");
        ApplyFilters();
    } else {
        passErr = L"口令不正确，请再试一次";
        passInput.clear();
        if (hEdit[EK_PASS]) SetWindowTextW(hEdit[EK_PASS], L"");
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

void App::SubmitFirst(bool skip) {
    if (skip) {
        settings.initialised = true;
        settings.locked = false;
        settings.passHash.clear();
        SaveSettings(settings);
        mode = 2;
        passInput.clear();
        passErr.clear();
        DeactivateEdit();
        ApplyFilters();
    } else {
        CommitEdit();
        std::wstring p = TrimW(passInput);
        if (p.size() < 4) {
            passErr = L"口令至少需要 4 位字符，或点击下方“暂不设置”";
            InvalidateRect(hwnd, NULL, FALSE);
            return;
        }
        settings.initialised = true;
        settings.locked = true;
        settings.passHash = HashPass(p);
        SaveSettings(settings);
        mode = 2;
        passInput.clear();
        passErr.clear();
        DeactivateEdit();
        ApplyFilters();
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

// ---------------- 交互 ----------------
// 右上角自绘窗口按钮的矩形（逻辑坐标）：i 0=最小化 1=最大化/还原 2=关闭
ui::RectF App::WinBtnRect(int i) const {
    float x = (float)W - WINBTN_RIGHT - (float)(3 - i) * WINBTN_W - (float)(2 - i) * WINBTN_GAP;
    return ui::RectF(x, WINBTN_TOP, WINBTN_W, WINBTN_H);
}

int App::WinButtonIndexAt(float lx, float ly) const {
    for (int i = 0; i < 3; ++i) {
        ui::RectF r = WinBtnRect(i);
        if (lx >= r.X && lx <= r.X + r.Width && ly >= r.Y && ly <= r.Y + r.Height) return i;
    }
    return -1;
}

bool App::IsMaximized() const {
    return hwnd != NULL && IsZoomed(hwnd) != 0;
}

int App::HitTest(float x, float y) const {
    for (int i = (int)hits.size() - 1; i >= 0; --i) {
        if (hits[i].contains(x, y)) return i;
    }
    return -1;
}

void App::AddHit(const ui::RectF& r, int id, int data) {
    ui::RectF rr = r;
    if (hasClip) {
        float x1 = (rr.X > clipRect.X) ? rr.X : clipRect.X;
        float y1 = (rr.Y > clipRect.Y) ? rr.Y : clipRect.Y;
        float x2a = rr.X + rr.Width, x2b = clipRect.X + clipRect.Width;
        float y2a = rr.Y + rr.Height, y2b = clipRect.Y + clipRect.Height;
        float x2 = (x2a < x2b) ? x2a : x2b;
        float y2 = (y2a < y2b) ? y2a : y2b;
        if (x2 <= x1 + 1.0f || y2 <= y1 + 1.0f) return;
        rr = ui::RectF(x1, y1, x2 - x1, y2 - y1);
    }
    ui::Hit h;
    h.x = rr.X; h.y = rr.Y; h.w = rr.Width; h.h = rr.Height; h.id = id; h.data = data;
    hits.push_back(h);
}

void App::SetPage(Page p) {
    if (p == page) return;
    if (page == PG_NOTES) {
        if (noteSel >= 0 && noteDirty) SaveNote(true);
        noteScroll = 0;
    }
    if (page == PG_SETTINGS) {
        passInput.clear();
        passMsg.clear();
        dataMsg.clear();
        if (hEdit[EK_PASS]) SetWindowTextW(hEdit[EK_PASS], L"");
    }
    DeactivateEdit();
    page = p;
    hotId = 0; hotData = 0;
    InvalidateRect(hwnd, NULL, FALSE);
}

void App::GoScroll(int pg, int delta) {
    if (pg < 0 || pg >= PG_COUNT) return;
    int viewH = H - 100;
    int maxS = (int)contentH[pg] - viewH;
    if (maxS < 0) maxS = 0;
    scroll[pg] = ClampI(scroll[pg] + delta, 0, maxS);
}

void App::OpenDataFolder() {
    ShellExecuteW(NULL, L"open", DataDir().c_str(), NULL, NULL, SW_SHOWNORMAL);
}

void App::Click(int id, int data) {
    switch (id) {
        case ACT_NAV: SetPage((Page)data); break;
        case ACT_QUICK_START: case ACT_JUMP_PRACTICE: SetPage(PG_PRACTICE); break;
        case ACT_JUMP_WRONG: SetPage(PG_WRONG); scroll[PG_WRONG] = 0; break;
        case ACT_QUICK_NOTE:
            SetPage(PG_NOTES);
            if (noteSel < 0) NewNote();
            break;
        case ACT_FILTER_SUBJECT: fSubject = data; ApplyFilters(); break;
        case ACT_FILTER_YEAR: fYear = data; ApplyFilters(); break;
        case ACT_FILTER_TYPE: fType = data; ApplyFilters(); break;
        case ACT_RESET_FILTER: fSubject = 0; fYear = 0; fType = 0; ApplyFilters(); break;
        case ACT_PICK_OPTION: PickOption(data); break;
        case ACT_SUBMIT: Submit(); break;
        case ACT_NEXT: NextQ(1); break;
        case ACT_PREV: NextQ(-1); break;
        case ACT_SHOW_ANSWER: { const Question* q = CurQ(); if (q && IsSubjType(q->type)) showAns = true; } break;
        case ACT_SELF_RIGHT: SelfEval(true); break;
        case ACT_SELF_WRONG: SelfEval(false); break;
        case ACT_WRONG_TOGGLE:
            wrongExpand = (wrongExpand == data) ? -1 : data;
            break;
        case ACT_WRONG_OPEN:
            page = PG_WRONG;
            wrongExpand = data;
            scroll[PG_WRONG] = 0;
            break;
        case ACT_WRONG_REDO:
            if (data >= 0 && data < (int)wrongs.size()) JumpToQuestion(wrongs[data].qid);
            break;
        case ACT_WRONG_MASTER: ToggleMaster(data); break;
        case ACT_WRONG_REMOVE: RemoveWrong(data); break;
        case ACT_NOTE_NEW: NewNote(); break;
        case ACT_NOTE_SELECT: SelectNote(data); break;
        case ACT_NOTE_SAVE: SaveNote(false); break;
        case ACT_NOTE_DELETE: DeleteNote(); break;
        case ACT_NOTE_SUBJECT:
            if (noteSel >= 0) { noteSubject = ClampI(data, 0, 4); noteDirty = true; }
            break;
        case ACT_EDIT: {
            EditKind k = (EditKind)data;
            if (k > EK_NONE && k < EK_COUNT && editReqValid[k]) ActivateEdit(k);
            break;
        }
        case ACT_LOGIN_SUBMIT: SubmitLogin(); break;
        case ACT_FIRST_SET: SubmitFirst(false); break;
        case ACT_FIRST_SKIP: SubmitFirst(true); break;
        case ACT_THEME:
            settings.accent = ClampI(data, 0, 3);
            ApplyAccent();
            SaveSettings(settings);
            break;
        case ACT_SET_PASS: {
            std::wstring p = TrimW(passInput);
            if (p.size() < 4) {
                passMsg = L"口令至少需要 4 位字符";
                passMsgOk = false;
            } else {
                settings.passHash = HashPass(p);
                settings.locked = true;
                settings.initialised = true;
                SaveSettings(settings);
                passInput.clear();
                if (hEdit[EK_PASS]) SetWindowTextW(hEdit[EK_PASS], L"");
                passMsg = L"访问口令已启用，下次启动软件时需要输入此口令";
                passMsgOk = true;
            }
            break;
        }
        case ACT_CLEAR_PASS: {
            if (!settings.locked) {
                passMsg = L"当前没有启用访问口令";
                passMsgOk = false;
            } else if (HashPass(TrimW(passInput)) == settings.passHash) {
                settings.locked = false;
                settings.passHash.clear();
                SaveSettings(settings);
                passInput.clear();
                if (hEdit[EK_PASS]) SetWindowTextW(hEdit[EK_PASS], L"");
                passMsg = L"访问口令已关闭，下次启动将直接进入";
                passMsgOk = true;
            } else {
                passMsg = L"当前口令不正确，无法关闭（请先在上方输入当前口令）";
                passMsgOk = false;
            }
            break;
        }
        case ACT_RELOAD: {
            DeactivateEdit();
            std::wstring keepSelQ;
            if (noteSel >= 0 && noteSel < (int)notes.size()) keepSelQ = notes[noteSel].id;
            LoadAll();
            noteSel = -1;
            for (int i = 0; i < (int)notes.size(); ++i) if (notes[i].id == keepSelQ) { SelectNote(i); break; }
            dataMsg = bankErr.empty() ? (L"已重新加载：题库 " + std::to_wstring((int)bank.size()) + L" 题，错题 " + std::to_wstring((int)wrongs.size()) + L" 条，笔记 " + std::to_wstring((int)notes.size()) + L" 篇") : bankErr;
            dataMsgOk = bankErr.empty();
            break;
        }
        case ACT_OPEN_DATA: OpenDataFolder(); break;
        // 自绘窗口按钮：融入界面的右上角控制键
        case ACT_WIN_MIN: ShowWindow(hwnd, SW_MINIMIZE); break;
        case ACT_WIN_MAX: ShowWindow(hwnd, IsZoomed(hwnd) ? SW_RESTORE : SW_MAXIMIZE); break;
        case ACT_WIN_CLOSE: PostMessageW(hwnd, WM_CLOSE, 0, 0); break;
        default: break;
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

// ---------------- 鼠标 / 键盘 ----------------
void App::OnMouseMove(int x, int y) {
    if (bootActive) return;   // 开机动画期间不响应悬停
    TRACKMOUSEEVENT tme;
    tme.cbSize = sizeof(tme);
    tme.dwFlags = TME_LEAVE;
    tme.hwndTrack = hwnd;
    tme.dwHoverTime = 0;
    TrackMouseEvent(&tme);

    int idx = HitTest((float)x / scale, (float)y / scale);
    int nid = 0, ndata = 0;
    if (idx >= 0) { nid = hits[idx].id; ndata = hits[idx].data; }
    if (nid != hotId || ndata != hotData) {
        hotId = nid; hotData = ndata;
        InvalidateRect(hwnd, NULL, FALSE);
    }
}

void App::OnMouseLeave() {
    if (hotId != 0 || hotData != 0) {
        hotId = 0; hotData = 0;
        InvalidateRect(hwnd, NULL, FALSE);
    }
}

void App::OnLButtonDown(int x, int y) {
    if (bootActive) { SkipBoot(); return; }   // 点击跳过开机动画
    DeactivateEdit();
    SetFocus(hwnd);
    int idx = HitTest((float)x / scale, (float)y / scale);
    if (idx >= 0) {
        pressId = hits[idx].id;
        pressData = hits[idx].data;
        mouseDown = true;
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

void App::OnLButtonUp(int x, int y) {
    if (!mouseDown) return;
    mouseDown = false;
    int idx = HitTest((float)x / scale, (float)y / scale);
    if (idx >= 0 && hits[idx].id == pressId && hits[idx].data == pressData) {
        int id = pressId, data = pressData;
        pressId = 0; pressData = 0;
        Click(id, data);
    } else {
        InvalidateRect(hwnd, NULL, FALSE);
    }
}

void App::OnMouseWheel(int delta, int x, int y) {
    if (bootActive) return;
    if (mode != 2) return;
    int step = delta / 120;
    if (step == 0) step = (delta > 0) ? 1 : ((delta < 0) ? -1 : 0);
    if (step == 0) return;
    x = (int)((float)x / scale);
    if (page == PG_NOTES) {
        // 左侧笔记列表滚动
        if (x < 248 + 300) {
            int listH = H - 100 - 152;
            int cnt = (int)notes.size();
            int maxS = cnt * 78 - listH;
            if (maxS < 0) maxS = 0;
            noteScroll = ClampI(noteScroll - step * 54, 0, maxS);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return;
    }
    GoScroll(page, -step * 60);
    InvalidateRect(hwnd, NULL, FALSE);
}

void App::OnKey(int vk) {
    if (bootActive) {
        if (vk == VK_ESCAPE || vk == VK_RETURN || vk == VK_SPACE) SkipBoot();
        return;
    }
    if (mode == 1) {
        if (vk == VK_RETURN) SubmitLogin();
        return;
    }
    if (mode == 0) {
        if (vk == VK_RETURN) SubmitFirst(false);
        return;
    }
    if (activeEdit != EK_NONE) return;
    if (page == PG_PRACTICE) {
        const Question* q = CurQ();
        if (!q) return;
        if (vk == VK_RETURN) {
            if (IsSubjType(q->type)) {
                if (!showAns) showAns = true;
                else if (selfDone) NextQ(1);
            } else if (!submitted) {
                Submit();
            } else {
                NextQ(1);
            }
        } else if (vk == VK_LEFT) {
            NextQ(-1);
        } else if (vk == VK_RIGHT) {
            NextQ(1);
        } else if (vk >= 'A' && vk <= 'H') {
            PickOption(vk - 'A');
        } else if (vk >= '1' && vk <= '8') {
            PickOption(vk - '1');
        } else if (vk >= VK_NUMPAD1 && vk <= VK_NUMPAD8) {
            PickOption(vk - VK_NUMPAD1);
        } else if (vk == VK_PRIOR) {
            GoScroll(page, -400);
        } else if (vk == VK_NEXT) {
            GoScroll(page, 400);
        }
        InvalidateRect(hwnd, NULL, FALSE);
    } else {
        if (vk == VK_PRIOR) { GoScroll(page, -400); InvalidateRect(hwnd, NULL, FALSE); }
        else if (vk == VK_NEXT) { GoScroll(page, 400); InvalidateRect(hwnd, NULL, FALSE); }
    }
}

void App::OnAppActivate(bool active) {
    if (!active && activeEdit != EK_NONE) {
        CommitEdit();
    }
}

// ---------------- 绘制总入口 ----------------
void App::OnPaint() {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    if (physW < 10 || physH < 10) { EndPaint(hwnd, &ps); return; }

    if (!memDC || bmpW != physW || bmpH != physH) {
        if (memDC) {
            SelectObject(memDC, memOld);
            DeleteObject(memBmp);
            DeleteDC(memDC);
            memDC = NULL;
        }
        HDC sdc = GetDC(hwnd);
        memDC = CreateCompatibleDC(sdc);
        memBmp = CreateCompatibleBitmap(sdc, physW, physH);
        memOld = (HBITMAP)SelectObject(memDC, memBmp);
        ReleaseDC(hwnd, sdc);
        bmpW = physW; bmpH = physH;
    }

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(ui::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(ui::TextRenderingHintClearTypeGridFit);
        // 逻辑坐标（1180x740 起的 1x 布局）整体等比缩放到物理像素：字号、间距、圆角一起放大
        Gdiplus::Matrix xf(scale, 0.0f, 0.0f, scale, 0.0f, 0.0f);
        g.SetTransform(&xf);
        Draw(g);
        g.Flush(Gdiplus::FlushIntentionSync);
    }

    BitBlt(hdc, 0, 0, physW, physH, memDC, 0, 0, SRCCOPY);
    EndPaint(hwnd, &ps);

    SyncEditPos();

    // 登录 / 首次引导页自动聚焦口令框（开机动画期间不聚焦）
    if (mode != 2 && !bootActive) {
        EditKind k = (mode == 1) ? EK_PASS : EK_FIRST;
        if (activeEdit == EK_NONE && editReqValid[k]) ActivateEdit(k);
    }
}
