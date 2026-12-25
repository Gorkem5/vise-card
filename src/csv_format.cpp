#include "csv_format.hpp"

namespace {

const char* kHeader = "pattern,kind,field,value,detail";

std::string quote(const std::string& s) {
    bool need = s.find_first_of(",\"\r\n") != std::string::npos ||
                (!s.empty() && (s.front() == ' ' || s.back() == ' '));
    if (!need) return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += '"';
        out += c;
    }
    out += '"';
    return out;
}

void put_row(std::string& out, const std::string& pattern, const char* kind,
             const std::string& field, const std::string& value, const std::string& detail = "") {
    out += quote(pattern) + "," + kind + "," + quote(field) + "," + quote(value) + "," +
           quote(detail) + "\n";
}

// newlines inside a cell make no sense for our model, flatten them
std::string clean(const std::string& s) {
    std::string out;
    for (char c : s) out += (c == '\n' || c == '\r') ? ' ' : c;
    return trim(out);
}

}  // namespace

std::vector<std::vector<std::string>> parse_csv_rows(const std::string& text_in,
                                                     std::vector<int>* row_lines) {
    std::string text = text_in;
    if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) text.erase(0, 3);  // excel BOM

    std::vector<std::vector<std::string>> rows;
    std::vector<std::string> row;
    std::string cell;
    bool in_quotes = false;
    bool cell_started = false;
    int line = 1;
    int row_start = 1;

    auto end_cell = [&]() {
        row.push_back(cell);
        cell.clear();
        cell_started = false;
    };
    auto end_row = [&]() {
        end_cell();
        // a completely empty line is not a row
        if (!(row.size() == 1 && row[0].empty())) {
            rows.push_back(row);
            if (row_lines) row_lines->push_back(row_start);
        }
        row.clear();
    };

    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (in_quotes) {
            if (c == '"') {
                if (i + 1 < text.size() && text[i + 1] == '"') {
                    cell += '"';
                    i++;
                } else {
                    in_quotes = false;
                }
            } else {
                if (c == '\n') line++;
                cell += c;
            }
            continue;
        }
        if (c == '"' && !cell_started) {
            in_quotes = true;
            cell_started = true;
        } else if (c == ',') {
            end_cell();
        } else if (c == '\r') {
            if (i + 1 < text.size() && text[i + 1] == '\n') i++;
            end_row();
            line++;
            row_start = line;
        } else if (c == '\n') {
            end_row();
            line++;
            row_start = line;
        } else {
            cell += c;
            cell_started = true;
        }
    }
    if (in_quotes) throw ParseError("unterminated quoted field", line);
    if (cell_started || !cell.empty() || !row.empty()) end_row();
    return rows;
}

std::vector<Pattern> parse_csv(const std::string& text) {
    std::vector<int> lines;
    auto rows = parse_csv_rows(text, &lines);
    std::vector<Pattern> out;
    if (rows.empty()) return out;

    // first row has to be the header
    {
        std::string joined;
        auto& head = rows[0];
        while (!head.empty() && trim(head.back()).empty()) head.pop_back();
        for (size_t i = 0; i < head.size(); i++) {
            if (i) joined += ",";
            joined += to_lower(trim(head[i]));
        }
        if (joined != kHeader)
            throw ParseError(std::string("expected header '") + kHeader + "'", 1);
    }

    for (size_t r = 1; r < rows.size(); r++) {
        auto& row = rows[r];
        int rowno = lines[r];
        for (size_t k = 5; k < row.size(); k++)
            if (!trim(row[k]).empty())
                throw ParseError("too many columns (is there an unquoted comma?)", rowno);
        row.resize(5);
        std::string kind = to_lower(trim(row[1]));
        std::string field = clean(row[2]);
        std::string value = clean(row[3]);
        std::string detail = clean(row[4]);

        if (kind == "pattern") {
            Pattern p;
            p.name = value.empty() ? clean(row[0]) : value;
            if (p.name.empty()) throw ParseError("pattern row without a name", rowno);
            out.push_back(p);
            continue;
        }
        if (out.empty()) throw ParseError("row before the first 'pattern' row", rowno);
        Pattern& p = out.back();

        if (kind == "info") {
            std::string key = to_lower(field);
            if (key == "aka") {
                if (!value.empty()) p.aka.push_back(value);
            } else if (key == "type") p.type = value;
            else if (key == "by") p.originator = value;
            else if (key == "hook") p.hook = parse_hook(value);
            else if (key == "thread") p.thread = value;
            else throw ParseError("unknown info field '" + field + "'", rowno);
        } else if (kind == "material") {
            if (field.empty() || value.empty())
                throw ParseError("material needs a slot and an item", rowno);
            p.materials.push_back({field, value, detail});
        } else if (kind == "step") {
            // TODO: sort by the number column, right now it's file order

            p.steps.push_back(value);
        } else if (kind == "note") {
            if (!value.empty()) {
                if (!p.notes.empty()) p.notes += '\n';
                p.notes += value;
            }
        } else {
            throw ParseError("unknown kind '" + kind + "'", rowno);
        }
    }
    return out;
}

std::string write_csv(const std::vector<Pattern>& patterns) {
    std::string out = std::string(kHeader) + "\n";
    for (const auto& p : patterns) {
        put_row(out, p.name, "pattern", "", p.name);
        for (auto& a : p.aka) put_row(out, p.name, "info", "aka", a);
        if (!p.type.empty()) put_row(out, p.name, "info", "type", p.type);
        if (!p.originator.empty()) put_row(out, p.name, "info", "by", p.originator);
        if (!p.hook.empty()) put_row(out, p.name, "info", "hook", format_hook(p.hook));
        if (!p.thread.empty()) put_row(out, p.name, "info", "thread", p.thread);
        for (auto& m : p.materials) put_row(out, p.name, "material", m.slot, m.item, m.detail);
        for (size_t i = 0; i < p.steps.size(); i++)
            put_row(out, p.name, "step", std::to_string(i + 1), p.steps[i]);
        for (auto& line : split_lines(p.notes)) put_row(out, p.name, "note", "", line);
    }
    return out;
}
