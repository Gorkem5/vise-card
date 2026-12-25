#include "formats.hpp"

#include <fstream>
#include <sstream>

#include "csv_format.hpp"
#include "fly_format.hpp"
#include "json_format.hpp"
#include "md_format.hpp"

const char* format_name(Format f) {
    switch (f) {
        case Format::Fly: return "fly";
        case Format::Csv: return "csv";
        case Format::Md: return "md";
        case Format::Json: return "json";
    }
    return "?";
}

bool format_from_name(const std::string& name, Format& out) {
    std::string n = to_lower(name);
    if (n == "fly") out = Format::Fly;
    else if (n == "csv") out = Format::Csv;
    else if (n == "md" || n == "markdown") out = Format::Md;
    else if (n == "json") out = Format::Json;
    else return false;
    return true;
}

bool format_from_path(const std::string& path, Format& out) {
    size_t dot = path.rfind('.');
    if (dot == std::string::npos) return false;
    return format_from_name(path.substr(dot + 1), out);
}

std::vector<Pattern> read_patterns(const std::string& text, Format f) {
    switch (f) {
        case Format::Fly: return parse_fly(text);
        case Format::Csv: return parse_csv(text);
        case Format::Md: return parse_md(text);
        case Format::Json: break;
    }
    throw std::runtime_error("json can only be written, not read");
}

std::string write_patterns(const std::vector<Pattern>& patterns, Format f) {
    switch (f) {
        case Format::Fly: return write_fly(patterns);
        case Format::Csv: return write_csv(patterns);
        case Format::Md: return write_md(patterns);
        case Format::Json: return write_json(patterns);
    }
    return "";
}

std::string read_text_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void write_text_file(const std::string& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("cannot write " + path);
    out << text;
}
