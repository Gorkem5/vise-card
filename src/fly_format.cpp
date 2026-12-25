#include "fly_format.hpp"

#include <algorithm>
#include <cctype>
#include <set>

namespace {

enum class Section { Header, Materials, Steps, Notes };

// split on | but not on \|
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

}  // namespace

std::vector<Pattern> parse_fly(const std::string& text) {
    std::vector<Pattern> out;
    Section section = Section::Header;
    int lineno = 0;
    std::set<std::string> seen;  // header keys of the current pattern

    for (const auto& raw : split_lines(text)) {
        lineno++;
        std::string t = trim(raw);
        if (t.empty()) continue;
        bool indented = std::isspace(static_cast<unsigned char>(raw[0]));

        if (!indented && t[0] == '#') {
            Pattern p;
            p.name = trim(t.substr(1));
            if (p.name.empty()) throw ParseError("pattern has no name", lineno);
            out.push_back(p);
            seen.clear();
            section = Section::Header;
            continue;
        }
        if (out.empty()) throw ParseError("expected '# Pattern name' before anything else", lineno);
        Pattern& p = out.back();

        if (!indented) {
            size_t colon = t.find(':');
            if (colon == std::string::npos)
                throw ParseError("expected 'key: value', got '" + t + "'", lineno);
            std::string key = to_lower(trim(t.substr(0, colon)));
            std::string value = trim(t.substr(colon + 1));

            if (key == "materials" || key == "steps" || key == "notes") {
                if (!value.empty()) throw ParseError("'" + key + ":' takes an indented block", lineno);
                section = key == "materials" ? Section::Materials
                          : key == "steps"   ? Section::Steps
                                             : Section::Notes;
                continue;
            }
            section = Section::Header;
            if (!seen.insert(key).second)
                throw ParseError("duplicate key '" + key + "'", lineno);
            if (key == "aka") p.aka = parse_aka(value);
            else if (key == "type") p.type = value;
            else if (key == "by") p.originator = value;
            else if (key == "hook") p.hook = parse_hook(value);
            else if (key == "thread") p.thread = value;
            else throw ParseError("unknown key '" + key + "'", lineno);
            continue;
        }

        switch (section) {
            case Section::Header:
                throw ParseError("indented line outside of a block", lineno);
            case Section::Materials: {
                auto f = split_fields(t);
                if (f.size() < 2 || f.size() > 3 || f[0].empty() || f[1].empty())
                    throw ParseError("material should look like 'slot | item | detail'", lineno);
                p.materials.push_back({f[0], f[1], f.size() == 3 ? f[2] : ""});
                break;
            }
            case Section::Steps: {
                std::string rest;
                if (strip_step_number(t, rest)) {
                    p.steps.push_back(rest);
                } else if (!p.steps.empty()) {
                    // wrapped line, glue it to the previous step
                    p.steps.back() += " " + t;
                } else {
                    p.steps.push_back(t);
                }
                break;
            }
            case Section::Notes:
                if (!p.notes.empty()) p.notes += '\n';
                p.notes += t;
                break;
        }
    }
    return out;
}

std::string write_fly(const std::vector<Pattern>& patterns) {
    std::string out;
    for (size_t n = 0; n < patterns.size(); n++) {
        const Pattern& p = patterns[n];
        if (n) out += '\n';
        out += "# " + p.name + "\n";
        if (!p.aka.empty()) out += "aka: " + join_aka(p.aka) + "\n";
        if (!p.type.empty()) out += "type: " + p.type + "\n";
        if (!p.originator.empty()) out += "by: " + p.originator + "\n";
        if (!p.hook.empty()) out += "hook: " + format_hook(p.hook) + "\n";
        if (!p.thread.empty()) out += "thread: " + p.thread + "\n";

        if (!p.materials.empty()) {
            size_t wslot = 0, witem = 0;
            for (auto& m : p.materials) {
                wslot = std::max(wslot, escape_field(m.slot).size());
                witem = std::max(witem, escape_field(m.item).size());
            }
            out += "\nmaterials:\n";
            for (auto& m : p.materials) {
                std::string slot = escape_field(m.slot);
                std::string item = escape_field(m.item);
                out += "  " + slot + std::string(wslot - slot.size(), ' ') + " | " + item;
                if (!m.detail.empty()) {
                    out += std::string(witem - item.size(), ' ') + " | " + escape_field(m.detail);
                }
                out += '\n';
            }
        }
        if (!p.steps.empty()) {
            out += "\nsteps:\n";
            for (size_t i = 0; i < p.steps.size(); i++)
                out += "  " + std::to_string(i + 1) + ". " + p.steps[i] + "\n";
        }
        if (!p.notes.empty()) {
            out += "\nnotes:\n";
            for (auto& line : split_lines(p.notes)) out += "  " + line + "\n";
        }
    }
    return out;
}
