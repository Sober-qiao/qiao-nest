// store.cpp - 数据读写实现
#include "store.h"
#include "json.hpp"
#include <cstdio>

const wchar_t* kSubjects[7] = { L"数学一", L"数学二", L"数学三", L"数据结构", L"计算机组成原理", L"操作系统", L"计算机网络" };
const int kSubjectCount = 7;
const wchar_t* kTypes[5] = { L"单选", L"多选", L"判断", L"填空", L"解答" };
const int kTypeCount = 5;
const int kYears[3] = { 2025, 2024, 2023 };

std::wstring BankPath() { return DataDir() + L"\\bank.json"; }
std::wstring WrongPath() { return DataDir() + L"\\wrongbook.json"; }
std::wstring NotePath() { return DataDir() + L"\\notes.json"; }
std::wstring ProgressPath() { return DataDir() + L"\\progress.json"; }
std::wstring SettingsPath() { return DataDir() + L"\\settings.json"; }

bool LoadBank(std::vector<Question>& out, std::wstring& err) {
    out.clear();
    std::string raw;
    if (!ReadAll(BankPath(), raw)) {
        err = L"找不到题库文件：" + BankPath();
        return false;
    }
    mj::J root;
    if (!mj::Parse(raw, root) || !root.isObj()) {
        err = L"题库文件格式错误（JSON 解析失败）：" + BankPath();
        return false;
    }
    const mj::J* qs = root.find("questions");
    if (!qs || !qs->isArr()) {
        err = L"题库文件缺少 questions 数组";
        return false;
    }
    for (size_t i = 0; i < qs->a.size(); ++i) {
        const mj::J& q = qs->a[i];
        if (!q.isObj()) continue;
        Question item;
        item.id = U2W(q.gs("id"));
        item.group = U2W(q.gs("group"));
        item.subject = U2W(q.gs("subject"));
        item.year = (int)q.gn("year", 0);
        item.type = U2W(q.gs("type", "单选"));
        item.tag = U2W(q.gs("tag"));
        item.stem = U2W(q.gs("stem"));
        item.answer = U2W(q.gs("answer"));
        item.analysis = U2W(q.gs("analysis"));
        item.source = U2W(q.gs("source"));
        const mj::J* ops = q.find("options");
        if (ops && ops->isArr()) {
            for (size_t k = 0; k < ops->a.size(); ++k) {
                if (ops->a[k].isStr()) item.options.push_back(U2W(ops->a[k].s));
            }
        }
        if (item.id.empty() || item.stem.empty()) continue;
        out.push_back(item);
    }
    if (out.empty()) {
        err = L"题库为空：" + BankPath();
        return false;
    }
    return true;
}

bool LoadWrongs(std::vector<WrongItem>& out) {
    out.clear();
    std::string raw;
    if (!ReadAll(WrongPath(), raw)) return true; // 文件不存在视为空
    mj::J root;
    if (!mj::Parse(raw, root) || !root.isObj()) return true;
    const mj::J* arr = root.find("items");
    if (!arr || !arr->isArr()) return true;
    for (size_t i = 0; i < arr->a.size(); ++i) {
        const mj::J& it = arr->a[i];
        if (!it.isObj()) continue;
        WrongItem w;
        w.qid = U2W(it.gs("qid"));
        w.wrongCount = (int)it.gn("wrongCount", 1);
        w.lastWrong = (long long)it.gn("lastWrong", 0);
        w.mastered = it.gb("mastered", false);
        if (!w.qid.empty()) out.push_back(w);
    }
    return true;
}

bool SaveWrongs(const std::vector<WrongItem>& v) {
    mj::J root = mj::J::obj();
    mj::J arr = mj::J::arr();
    for (size_t i = 0; i < v.size(); ++i) {
        mj::J it = mj::J::obj();
        it.set("qid", mj::J::str(W2U(v[i].qid)));
        it.set("wrongCount", mj::J::num((double)v[i].wrongCount));
        it.set("lastWrong", mj::J::num((double)v[i].lastWrong));
        it.set("mastered", mj::J::boolean(v[i].mastered));
        arr.push(it);
    }
    root.set("items", arr);
    return WriteAllAtomic(WrongPath(), mj::Dump(root));
}

bool LoadNotes(std::vector<Note>& out) {
    out.clear();
    std::string raw;
    if (!ReadAll(NotePath(), raw)) return true;
    mj::J root;
    if (!mj::Parse(raw, root) || !root.isObj()) return true;
    const mj::J* arr = root.find("notes");
    if (!arr || !arr->isArr()) return true;
    for (size_t i = 0; i < arr->a.size(); ++i) {
        const mj::J& it = arr->a[i];
        if (!it.isObj()) continue;
        Note n;
        n.id = U2W(it.gs("id"));
        n.title = U2W(it.gs("title"));
        n.content = U2W(it.gs("content"));
        n.subject = U2W(it.gs("subject", "通用"));
        n.updated = (long long)it.gn("updated", 0);
        n.created = (long long)it.gn("created", 0);
        if (n.id.empty()) continue;
        out.push_back(n);
    }
    return true;
}

bool SaveNotes(const std::vector<Note>& v) {
    mj::J root = mj::J::obj();
    mj::J arr = mj::J::arr();
    for (size_t i = 0; i < v.size(); ++i) {
        mj::J it = mj::J::obj();
        it.set("id", mj::J::str(W2U(v[i].id)));
        it.set("title", mj::J::str(W2U(v[i].title)));
        it.set("content", mj::J::str(W2U(v[i].content)));
        it.set("subject", mj::J::str(W2U(v[i].subject)));
        it.set("updated", mj::J::num((double)v[i].updated));
        it.set("created", mj::J::num((double)v[i].created));
        arr.push(it);
    }
    root.set("notes", arr);
    return WriteAllAtomic(NotePath(), mj::Dump(root));
}

bool LoadRecords(std::vector<Record>& out) {
    out.clear();
    std::string raw;
    if (!ReadAll(ProgressPath(), raw)) return true;
    mj::J root;
    if (!mj::Parse(raw, root) || !root.isObj()) return true;
    const mj::J* arr = root.find("records");
    if (!arr || !arr->isArr()) return true;
    for (size_t i = 0; i < arr->a.size(); ++i) {
        const mj::J& it = arr->a[i];
        if (!it.isObj()) continue;
        Record r;
        r.qid = U2W(it.gs("qid"));
        r.correct = it.gb("correct", false);
        r.ts = (long long)it.gn("ts", 0);
        if (!r.qid.empty()) out.push_back(r);
    }
    return true;
}

bool SaveRecords(const std::vector<Record>& v) {
    mj::J root = mj::J::obj();
    mj::J arr = mj::J::arr();
    for (size_t i = 0; i < v.size(); ++i) {
        mj::J it = mj::J::obj();
        it.set("qid", mj::J::str(W2U(v[i].qid)));
        it.set("correct", mj::J::boolean(v[i].correct));
        it.set("ts", mj::J::num((double)v[i].ts));
        arr.push(it);
    }
    root.set("records", arr);
    return WriteAllAtomic(ProgressPath(), mj::Dump(root));
}

bool LoadSettings(Settings& s) {
    s = Settings();
    std::string raw;
    if (!ReadAll(SettingsPath(), raw)) return false;
    mj::J root;
    if (!mj::Parse(raw, root) || !root.isObj()) return false;
    s.initialised = root.gb("initialised", true);
    s.locked = root.gb("locked", false);
    s.passHash = U2W(root.gs("passHash"));
    s.accent = (int)root.gn("accent", 0);
    s.user = U2W(root.gs("user", ""));
    return true;
}

bool SaveSettings(const Settings& s) {
    mj::J root = mj::J::obj();
    root.set("initialised", mj::J::boolean(s.initialised));
    root.set("locked", mj::J::boolean(s.locked));
    root.set("passHash", mj::J::str(W2U(s.passHash)));
    root.set("accent", mj::J::num((double)s.accent));
    root.set("user", mj::J::str(W2U(s.user)));
    return WriteAllAtomic(SettingsPath(), mj::Dump(root));
}
