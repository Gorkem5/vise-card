#include "pattern.hpp"

#include <algorithm>
#include <cctype>

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) a++;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) b--;
    return s.substr(a, b - a);
}

std::string to_lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

std::vector<std::string> split_lines(const std::string& text) {
    std::vector<std::string> lines;
    std::string cur;
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (c == '\r') {
            if (i + 1 < text.size() && text[i + 1] == '\n') i++;
            lines.push_back(cur);
            cur.clear();
        } else if (c == '\n') {
            lines.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

std::vector<std::string> split_fields(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '\\' && i + 1 < s.size() && (s[i + 1] == '|' || s[i + 1] == '\\')) {
            cur += s[i + 1];
            i++;
        } else if (s[i] == '|') {
            out.push_back(trim(cur));
            cur.clear();
        } else {
            cur += s[i];
        }
    }
    out.push_back(trim(cur));
    return out;
}

std::string escape_field(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '|' || c == '\\') out += '\\';
        out += c;
    }
    return out;
}

// "3. foo" or "3) foo" -> "foo". returns false if there's no number
bool strip_step_number(const std::string& t, std::string& rest) {
    size_t i = 0;
    while (i < t.size() && std::isdigit(static_cast<unsigned char>(t[i]))) i++;
    if (i == 0 || i >= t.size()) return false;
    if (t[i] != '.' && t[i] != ')') return false;
    if (i + 1 < t.size() && !std::isspace(static_cast<unsigned char>(t[i + 1]))) return false;
    rest = trim(t.substr(i + 1));
    return true;
}

// reads "12", "#12", "size 12", "10-14", "#10-#14"
static bool parse_size_range(const std::string& text, int& lo, int& hi) {
    std::string s = to_lower(trim(text));
    if (s.rfind("size", 0) == 0) s = trim(s.substr(4));
    size_t i = 0;
    auto number = [&](int& out) {
        if (i < s.size() && s[i] == '#') i++;
        size_t start = i;
        while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) i++;
        if (i == start || i - start > 3) return false;
        out = std::stoi(s.substr(start, i - start));
        return true;
    };
    int a = 0, b = 0;
    if (!number(a)) return false;
    b = a;
    if (i < s.size() && s[i] == '-') {
        i++;
        if (!number(b)) return false;
    }
    if (i != s.size()) return false;
    lo = std::min(a, b);
    hi = std::max(a, b);
    return true;
}

Hook parse_hook(const std::string& text) {
    Hook h;
    std::string t = trim(text);
    int lo = 0, hi = 0;
    if (parse_size_range(t, lo, hi)) {
        h.size_min = lo;
        h.size_max = hi;
        return h;
    }
    size_t comma = t.rfind(',');
    if (comma != std::string::npos && parse_size_range(t.substr(comma + 1), lo, hi)) {
        h.style = trim(t.substr(0, comma));
        h.size_min = lo;
        h.size_max = hi;
        return h;
    }
    h.style = t;
    return h;
}

std::string format_hook(const Hook& h) {
    std::string sizes;
    if (h.size_min > 0) {
        sizes = std::to_string(h.size_min);
        if (h.size_max != h.size_min) sizes += "-" + std::to_string(h.size_max);
    }
    if (h.style.empty()) return sizes;
    if (sizes.empty()) return h.style;
    return h.style + ", " + sizes;
}

std::vector<std::string> parse_aka(const std::string& text) {
    std::vector<std::string> out;
    for (auto& part : split(text, ';')) {
        std::string t = trim(part);
        if (!t.empty()) out.push_back(t);
    }
    return out;
}

std::string join_aka(const std::vector<std::string>& aka) {
    std::string out;
    for (size_t i = 0; i < aka.size(); i++) {
        if (i) out += "; ";
        out += aka[i];
    }
    return out;
}

std::string normalize_notes(const std::string& notes) {
    std::string out;
    for (auto& line : split_lines(notes)) {
        std::string t = trim(line);
        if (t.empty()) continue;
        if (!out.empty()) out += '\n';
        out += t;
    }
    return out;
}
