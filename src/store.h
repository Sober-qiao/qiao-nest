// store.h - 数据模型与本地持久化
#pragma once
#include <string>
#include <vector>
#include "util.h"

struct Question {
    std::wstring id;
    std::wstring group;     // 数学 / 408
    std::wstring subject;   // 数学一 / 数学二 / 数学三 / 数据结构 / 计算机组成原理 / 操作系统 / 计算机网络
    int year;               // 2023..2025
    std::wstring type;      // 单选 / 多选 / 判断 / 解答
    std::wstring tag;       // 考点
    std::wstring stem;      // 题干
    std::vector<std::wstring> options; // 选项（不含前缀字母）
    std::wstring answer;    // 单选:"A"；多选:"ABD"；判断:"A"/"B"；解答:参考答案
    std::wstring analysis;  // 解析
    std::wstring source;    // 来源说明
};

struct WrongItem {
    std::wstring qid;
    int wrongCount;
    long long lastWrong;
    bool mastered;
    WrongItem() : wrongCount(0), lastWrong(0), mastered(false) {}
};

struct Note {
    std::wstring id;
    std::wstring title;
    std::wstring content;
    std::wstring subject;
    long long updated;
    long long created;
    Note() : updated(0), created(0) {}
};

struct Record {
    std::wstring qid;
    bool correct;
    long long ts;
    Record() : correct(false), ts(0) {}
};

struct Settings {
    bool initialised;
    bool locked;
    std::wstring passHash;
    int accent;         // 0..3 主题色
    std::wstring user;
    Settings() : initialised(false), locked(false), accent(0) {}
};

// ---------- 路径 ----------
std::wstring BankPath();
std::wstring WrongPath();
std::wstring NotePath();
std::wstring ProgressPath();
std::wstring SettingsPath();

// ---------- 读写 ----------
bool LoadBank(std::vector<Question>& out, std::wstring& err);
bool LoadWrongs(std::vector<WrongItem>& out);
bool SaveWrongs(const std::vector<WrongItem>& v);
bool LoadNotes(std::vector<Note>& out);
bool SaveNotes(const std::vector<Note>& v);
bool LoadRecords(std::vector<Record>& out);
bool SaveRecords(const std::vector<Record>& v);
bool LoadSettings(Settings& s);
bool SaveSettings(const Settings& s);

// 科目 / 题型常量
extern const wchar_t* kSubjects[7];
extern const int kSubjectCount;
extern const wchar_t* kTypes[5];
extern const int kTypeCount;
extern const int kYears[3];

// 主观题类型（填空 / 解答）：不给选项，先看参考答案再自评
inline bool IsSubjType(const std::wstring& t) { return t == L"解答" || t == L"填空"; }
