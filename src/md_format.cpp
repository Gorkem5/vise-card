#include "md_format.hpp"

#include <set>

namespace {

enum class Section { Header, Materials, Steps, Notes };

bool starts_with(const std::string& s, const std::string& prefix) {
    return s.compare(0, prefix.size(), prefix) == 0;
}

// "| a | b | c |" -> {a, b, c}
std::vector<std::string> table_cells(const std::string& line) {
    std::string t = trim(line);
    if (!t.empty() && t.front() == '|') t.erase(0, 1);
    // closing pipe, unless it's an escaped one. write_md always leaves a space before
    // the closing pipe so a cell ending in a backslash can't confuse this.
    if (!t.empty() && t.back() == '|' && (t.size() == 1 || t[t.size() - 2] != '\\')) t.pop_back();
    return split_fields(t);
}

bool is_separator_row(const std::vector<std::string>& cells) {
    if (cells.empty()) return false;
    for (auto& c : cells) {
        if (c.empty()) return false;
        for (char ch : c)
            if (ch != '-' && ch != ':') return false;
    }
    return true;
}

}  // namespace

std::vector<Pattern> parse_md(const std::string& text) {
    std::vector<Pattern> out;
    Section section = Section::Header;
    int table_row = 0;
    int lineno = 0;
    std::set<std::string> seen;

    for (const auto& raw : split_lines(text)) {
        lineno++;
        std::string t = trim(raw);
        if (t.empty() || t == "---") continue;

        if (starts_with(t, "## ")) {
            Pattern p;
            p.name = trim(t.substr(3));
            if (p.name.empty()) throw ParseError("pattern has no name", lineno);
            out.push_back(p);
            seen.clear();
            section = Section::Header;
            continue;
        }
        if (out.empty()) {
            // allow a "# Title" before the first card, nothing else
            if (starts_with(t, "# ")) continue;
            throw ParseError("expected '## Pattern name'", lineno);
        }
        Pattern& p = out.back();

        if (starts_with(t, "### ")) {
            std::string h = to_lower(trim(t.substr(4)));
            if (h == "materials") {
                section = Section::Materials;
                table_row = 0;
            } else if (h == "steps") section = Section::Steps;
            else if (h == "notes") section = Section::Notes;
            else throw ParseError("unknown heading '" + h + "'", lineno);
            continue;
        }

        switch (section) {
            case Section::Header: {
                if (!starts_with(t, "- **")) throw ParseError("expected '- **Key:** value'", lineno);
                size_t end = t.find(":**");
                if (end == std::string::npos)
                    throw ParseError("expected '- **Key:** value'", lineno);
                std::string key = to_lower(trim(t.substr(4, end - 4)));
                std::string value = trim(t.substr(end + 3));
                if (!seen.insert(key).second) throw ParseError("duplicate key '" + key + "'", lineno);
                if (key == "also known as") p.aka = parse_aka(value);
                else if (key == "type") p.type = value;
                else if (key == "originator") p.originator = value;
                else if (key == "hook") p.hook = parse_hook(value);
                else if (key == "thread") p.thread = value;
                else throw ParseError("unknown key '" + key + "'", lineno);
                break;
            }
            case Section::Materials: {
                if (t[0] != '|') throw ParseError("expected a table row", lineno);
                auto cells = table_cells(t);
                table_row++;
                if (table_row == 1) break;  // header row
                if (table_row == 2) {
                    if (!is_separator_row(cells)) throw ParseError("expected |---|---|---|", lineno);
                    break;
                }
                if (cells.size() != 3)
                    throw ParseError("material row needs 3 cells (slot, material, detail), found " +
                                         std::to_string(cells.size()),
                                     lineno);
                if (cells[0].empty() || cells[1].empty())
                    throw ParseError("material row needs a slot and a material", lineno);
                p.materials.push_back({cells[0], cells[1], cells[2]});
                break;
            }
            case Section::Steps: {
                std::string rest;
                if (strip_step_number(t, rest)) p.steps.push_back(rest);
                else if (!p.steps.empty()) p.steps.back() += " " + t;
                else p.steps.push_back(t);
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

std::string write_md(const std::vector<Pattern>& patterns) {
    std::string out;
    for (size_t n = 0; n < patterns.size(); n++) {
        const Pattern& p = patterns[n];
        if (n) out += "---\n\n";
        out += "## " + p.name + "\n\n";

        std::string bullets;
        if (!p.aka.empty()) bullets += "- **Also known as:** " + join_aka(p.aka) + "\n";
        if (!p.type.empty()) bullets += "- **Type:** " + p.type + "\n";
        if (!p.originator.empty()) bullets += "- **Originator:** " + p.originator + "\n";
        if (!p.hook.empty()) bullets += "- **Hook:** " + format_hook(p.hook) + "\n";
        if (!p.thread.empty()) bullets += "- **Thread:** " + p.thread + "\n";
        if (!bullets.empty()) out += bullets + "\n";

        if (!p.materials.empty()) {
            out += "### Materials\n\n| Slot | Material | Detail |\n|---|---|---|\n";
            for (auto& m : p.materials)
                out += "| " + escape_field(m.slot) + " | " + escape_field(m.item) + " | " +
                       escape_field(m.detail) + " |\n";
            out += "\n";
        }
        if (!p.steps.empty()) {
            out += "### Steps\n\n";
            for (size_t i = 0; i < p.steps.size(); i++)
                out += std::to_string(i + 1) + ". " + p.steps[i] + "\n";
            out += "\n";
        }
        if (!p.notes.empty()) {
            out += "### Notes\n\n";
            for (auto& line : split_lines(p.notes)) out += line + "\n\n";
        }
    }
    return out;
}
