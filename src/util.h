// util.h - 通用工具：编码转换、时间、哈希、文件读写、路径
#pragma once
#include <windows.h>
#include <string>
#include <cstdio>
#include <cstring>
#include <ctime>

inline std::wstring U2W(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0);
    if (n <= 0) return L"";
    std::wstring w((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

inline std::string W2U(const std::wstring& s) {
    if (s.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0, NULL, NULL);
    if (n <= 0) return "";
    std::string u((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), &u[0], n, NULL, NULL);
    return u;
}

inline long long NowTs() { return (long long)time(NULL); }

inline struct tm LocalTm(long long ts) {
    time_t t = (time_t)ts;
    struct tm tmv;
    memset(&tmv, 0, sizeof(tmv));
    struct tm* p = localtime(&t);
    if (p) tmv = *p;
    return tmv;
}

inline std::wstring DateKey(long long ts) {
    struct tm t = LocalTm(ts);
    char b[32];
    sprintf(b, "%04d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
    return U2W(b);
}

inline std::wstring TodayKey() { return DateKey(NowTs()); }

inline std::wstring FmtDateTime(long long ts) {
    struct tm t = LocalTm(ts);
    char b[40];
    sprintf(b, "%04d-%02d-%02d %02d:%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min);
    return U2W(b);
}

inline std::wstring FmtShort(long long ts) {
    struct tm t = LocalTm(ts);
    char b[40];
    sprintf(b, "%02d-%02d %02d:%02d", t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min);
    return U2W(b);
}

inline std::wstring FmtMonthDay(long long ts) {
    struct tm t = LocalTm(ts);
    char b[24];
    sprintf(b, "%d月%d日", t.tm_mon + 1, t.tm_mday);
    return U2W(b);
}

inline std::wstring WeekDayName(long long ts) {
    static const wchar_t* names[7] = { L"周日", L"周一", L"周二", L"周三", L"周四", L"周五", L"周六" };
    struct tm t = LocalTm(ts);
    int w = t.tm_wday;
    if (w < 0 || w > 6) w = 0;
    return names[w];
}

// FNV-1a 64 + 盐，返回 16 位十六进制
inline std::wstring HashPass(const std::wstring& pass) {
    std::string s = "ky#2026:" + W2U(pass);
    unsigned long long h = 1469598103934665603ULL;
    for (size_t i = 0; i < s.size(); ++i) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    unsigned long hi = (unsigned long)(h >> 32);
    unsigned long lo = (unsigned long)(h & 0xFFFFFFFFULL);
    char buf[32];
    sprintf(buf, "%08lx%08lx", hi, lo);
    return U2W(buf);
}

inline std::wstring ExeDir() {
    wchar_t buf[MAX_PATH * 2];
    DWORD n = GetModuleFileNameW(NULL, buf, MAX_PATH * 2);
    std::wstring p(buf, (size_t)n);
    size_t pos = p.find_last_of(L"\\/");
    return pos == std::wstring::npos ? L"." : p.substr(0, pos);
}

inline std::wstring DataDir() {
    std::wstring d = ExeDir() + L"\\data";
    CreateDirectoryW(d.c_str(), NULL);
    return d;
}

inline bool FileExistsW(const std::wstring& path) {
    DWORD a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

inline bool ReadAll(const std::wstring& path, std::string& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD sz = GetFileSize(h, NULL);
    out.resize(sz);
    DWORD got = 0;
    if (sz > 0) {
        if (!ReadFile(h, &out[0], sz, &got, NULL)) { CloseHandle(h); return false; }
    }
    out.resize(got);
    CloseHandle(h);
    if (out.size() >= 3 && (unsigned char)out[0] == 0xEF && (unsigned char)out[1] == 0xBB && (unsigned char)out[2] == 0xBF) {
        out.erase(0, 3);
    }
    return true;
}

inline bool WriteAllAtomic(const std::wstring& path, const std::string& data) {
    std::wstring tmp = path + L".tmp";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0;
    BOOL ok = WriteFile(h, data.data(), (DWORD)data.size(), &wr, NULL);
    CloseHandle(h);
    if (!ok) { DeleteFileW(tmp.c_str()); return false; }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}

inline std::wstring TrimW(const std::wstring& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) ++a;
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) --b;
    return s.substr(a, b - a);
}

inline bool ContainsNoCase(const std::wstring& hay, const std::wstring& needle) {
    if (needle.empty()) return true;
    std::wstring h = hay, n = needle;
    CharLowerBuffW(&h[0], (DWORD)h.size());
    CharLowerBuffW(&n[0], (DWORD)n.size());
    return h.find(n) != std::wstring::npos;
}

inline int ClampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float ClampF(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
