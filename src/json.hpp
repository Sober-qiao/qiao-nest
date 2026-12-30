// json.hpp - 轻量级 JSON 解析与序列化（仅头文件，无第三方依赖）
// 支持：null / bool / number / string（含 \uXXXX 与代理对）/ array / object
#pragma once
#include <string>
#include <vector>
#include <utility>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>

namespace mj {

struct J {
    enum Type { NUL = 0, BOOL, NUM, STR, ARR, OBJ };
    Type t;
    bool b;
    double n;
    std::string s;
    std::vector<J> a;
    std::vector<std::pair<std::string, J> > o;

    J() : t(NUL), b(false), n(0) {}

    static J obj() { J j; j.t = OBJ; return j; }
    static J arr() { J j; j.t = ARR; return j; }
    static J str(const std::string& v) { J j; j.t = STR; j.s = v; return j; }
    static J num(double v) { J j; j.t = NUM; j.n = v; return j; }
    static J boolean(bool v) { J j; j.t = BOOL; j.b = v; return j; }

    bool isObj() const { return t == OBJ; }
    bool isArr() const { return t == ARR; }
    bool isStr() const { return t == STR; }
    bool isNum() const { return t == NUM; }
    bool isBool() const { return t == BOOL; }

    J& set(const std::string& k, const J& v) {
        if (t != OBJ) { t = OBJ; o.clear(); }
        for (size_t i = 0; i < o.size(); ++i) {
            if (o[i].first == k) { o[i].second = v; return *this; }
        }
        o.push_back(std::make_pair(k, v));
        return *this;
    }
    J& push(const J& v) {
        if (t != ARR) { t = ARR; a.clear(); }
        a.push_back(v);
        return *this;
    }

    const J* find(const std::string& k) const {
        if (t != OBJ) return NULL;
        for (size_t i = 0; i < o.size(); ++i) {
            if (o[i].first == k) return &o[i].second;
        }
        return NULL;
    }
    std::string gs(const std::string& k, const std::string& def = "") const {
        const J* p = find(k);
        return (p && p->t == STR) ? p->s : def;
    }
    double gn(const std::string& k, double def = 0) const {
        const J* p = find(k);
        return (p && p->t == NUM) ? p->n : def;
    }
    bool gb(const std::string& k, bool def = false) const {
        const J* p = find(k);
        return (p && p->t == BOOL) ? p->b : def;
    }
};

inline void AppendUtf8(std::string& o, unsigned cp) {
    if (cp < 0x80) {
        o += (char)cp;
    } else if (cp < 0x800) {
        o += (char)(0xC0 | (cp >> 6));
        o += (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        o += (char)(0xE0 | (cp >> 12));
        o += (char)(0x80 | ((cp >> 6) & 0x3F));
        o += (char)(0x80 | (cp & 0x3F));
    } else {
        o += (char)(0xF0 | (cp >> 18));
        o += (char)(0x80 | ((cp >> 12) & 0x3F));
        o += (char)(0x80 | ((cp >> 6) & 0x3F));
        o += (char)(0x80 | (cp & 0x3F));
    }
}

inline unsigned Hex4(const char* p) {
    unsigned v = 0;
    for (int k = 0; k < 4; ++k) {
        char c = p[k];
        unsigned d;
        if (c >= '0' && c <= '9') d = (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (unsigned)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') d = (unsigned)(c - 'A' + 10);
        else return 0;
        v = (v << 4) | d;
    }
    return v;
}

struct Parser {
    const std::string& s;
    size_t i;
    int depth;

    explicit Parser(const std::string& str) : s(str), i(0), depth(0) {}

    void ws() {
        while (i < s.size()) {
            char c = s[i];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') ++i;
            else break;
        }
    }

    bool parse(J& out) {
        ws();
        if (!value(out)) return false;
        ws();
        return i == s.size();
    }

    bool value(J& out) {
        ws();
        if (i >= s.size()) return false;
        if (++depth > 80) { --depth; return false; }
        char c = s[i];
        bool ok = false;
        if (c == '{') ok = obj_(out);
        else if (c == '[') ok = arr_(out);
        else if (c == '"') { out.t = J::STR; out.s.clear(); ok = str_(out.s); }
        else if (c == 't' && s.compare(i, 4, "true") == 0) { i += 4; out.t = J::BOOL; out.b = true; ok = true; }
        else if (c == 'f' && s.compare(i, 5, "false") == 0) { i += 5; out.t = J::BOOL; out.b = false; ok = true; }
        else if (c == 'n' && s.compare(i, 4, "null") == 0) { i += 4; out.t = J::NUL; ok = true; }
        else ok = num_(out);
        --depth;
        return ok;
    }

    bool num_(J& out) {
        const char* p = s.c_str() + i;
        char* end = NULL;
        double v = strtod(p, &end);
        if (end == p) return false;
        i = (size_t)(end - s.c_str());
        out.t = J::NUM;
        out.n = v;
        return true;
    }

    bool str_(std::string& out) {
        if (i >= s.size() || s[i] != '"') return false;
        ++i;
        while (i < s.size()) {
            char c = s[i++];
            if (c == '"') return true;
            if (c == '\\') {
                if (i >= s.size()) return false;
                char e = s[i++];
                switch (e) {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'u': {
                        if (i + 4 > s.size()) return false;
                        unsigned cp = Hex4(s.c_str() + i);
                        i += 4;
                        if (cp >= 0xD800 && cp <= 0xDBFF) {
                            if (i + 6 <= s.size() && s[i] == '\\' && s[i + 1] == 'u') {
                                unsigned lo = Hex4(s.c_str() + i + 2);
                                if (lo >= 0xDC00 && lo <= 0xDFFF) {
                                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                                    i += 6;
                                }
                            }
                        }
                        AppendUtf8(out, cp);
                        break;
                    }
                    default: return false;
                }
            } else {
                out += c;
            }
        }
        return false;
    }

    bool arr_(J& out) {
        ++i; // [
        out.t = J::ARR;
        out.a.clear();
        ws();
        if (i < s.size() && s[i] == ']') { ++i; return true; }
        while (true) {
            J v;
            if (!value(v)) return false;
            out.a.push_back(v);
            ws();
            if (i >= s.size()) return false;
            if (s[i] == ',') { ++i; continue; }
            if (s[i] == ']') { ++i; return true; }
            return false;
        }
    }

    bool obj_(J& out) {
        ++i; // {
        out.t = J::OBJ;
        out.o.clear();
        ws();
        if (i < s.size() && s[i] == '}') { ++i; return true; }
        while (true) {
            ws();
            std::string key;
            if (!str_(key)) return false;
            ws();
            if (i >= s.size() || s[i] != ':') return false;
            ++i;
            J v;
            if (!value(v)) return false;
            out.o.push_back(std::make_pair(key, v));
            ws();
            if (i >= s.size()) return false;
            if (s[i] == ',') { ++i; continue; }
            if (s[i] == '}') { ++i; return true; }
            return false;
        }
    }
};

inline bool Parse(const std::string& src, J& out) {
    Parser p(src);
    return p.parse(out);
}

inline void DumpStr(std::string& o, const std::string& v) {
    o += '"';
    for (size_t k = 0; k < v.size(); ++k) {
        unsigned char c = (unsigned char)v[k];
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            case '\b': o += "\\b"; break;
            case '\f': o += "\\f"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", (unsigned)c);
                    o += buf;
                } else {
                    o += (char)c;
                }
        }
    }
    o += '"';
}

inline void DumpTo(const J& v, int ind, int depth, std::string& o) {
    switch (v.t) {
        case J::NUL: o += "null"; break;
        case J::BOOL: o += v.b ? "true" : "false"; break;
        case J::NUM: {
            char buf[80];
            double x = v.n;
            if (x == (double)(long long)x && std::fabs(x) < 1e15) snprintf(buf, sizeof(buf), "%lld", (long long)x);
            else snprintf(buf, sizeof(buf), "%.10g", x);
            o += buf;
            break;
        }
        case J::STR: DumpStr(o, v.s); break;
        case J::ARR: {
            if (v.a.empty()) { o += "[]"; break; }
            o += "[\n";
            for (size_t k = 0; k < v.a.size(); ++k) {
                o.append((size_t)(depth + 1) * ind, ' ');
                DumpTo(v.a[k], ind, depth + 1, o);
                if (k + 1 < v.a.size()) o += ',';
                o += '\n';
            }
            o.append((size_t)depth * ind, ' ');
            o += ']';
            break;
        }
        case J::OBJ: {
            if (v.o.empty()) { o += "{}"; break; }
            o += "{\n";
            for (size_t k = 0; k < v.o.size(); ++k) {
                o.append((size_t)(depth + 1) * ind, ' ');
                DumpStr(o, v.o[k].first);
                o += ": ";
                DumpTo(v.o[k].second, ind, depth + 1, o);
                if (k + 1 < v.o.size()) o += ',';
                o += '\n';
            }
            o.append((size_t)depth * ind, ' ');
            o += '}';
            break;
        }
    }
}

inline std::string Dump(const J& v) {
    std::string o;
    DumpTo(v, 2, 0, o);
    return o;
}

} // namespace mj
