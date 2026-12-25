#include "json_format.hpp"

#include <cstdio>

namespace {

std::string jstr(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    out += '"';
    return out;
}

std::string str_array(const std::vector<std::string>& v, const std::string& indent) {
    if (v.empty()) return "[]";
    std::string out = "[\n";
    for (size_t i = 0; i < v.size(); i++) {
        out += indent + "  " + jstr(v[i]);
        out += i + 1 < v.size() ? ",\n" : "\n";
    }
    return out + indent + "]";
}

}  // namespace

std::string write_json(const std::vector<Pattern>& patterns) {
    if (patterns.empty()) return "[]\n";
    std::string out = "[\n";
    for (size_t n = 0; n < patterns.size(); n++) {
        const Pattern& p = patterns[n];
        out += "  {\n";
        out += "    \"name\": " + jstr(p.name) + ",\n";
        out += "    \"aka\": " + str_array(p.aka, "    ") + ",\n";
        out += "    \"type\": " + jstr(p.type) + ",\n";
        out += "    \"originator\": " + jstr(p.originator) + ",\n";
        out += "    \"hook\": {\"style\": " + jstr(p.hook.style) +
               ", \"size_min\": " + std::to_string(p.hook.size_min) +
               ", \"size_max\": " + std::to_string(p.hook.size_max) + "},\n";
        out += "    \"thread\": " + jstr(p.thread) + ",\n";

        out += "    \"materials\": ";
        if (p.materials.empty()) {
            out += "[]";
        } else {
            out += "[\n";
            for (size_t i = 0; i < p.materials.size(); i++) {
                const Material& m = p.materials[i];
                out += "      {\"slot\": " + jstr(m.slot) + ", \"item\": " + jstr(m.item) +
                       ", \"detail\": " + jstr(m.detail) + "}";
                out += i + 1 < p.materials.size() ? ",\n" : "\n";
            }
            out += "    ]";
        }
        out += ",\n";
        out += "    \"steps\": " + str_array(p.steps, "    ") + ",\n";
        out += "    \"notes\": " + str_array(split_lines(p.notes), "    ") + "\n";
        out += n + 1 < patterns.size() ? "  },\n" : "  }\n";
    }
    out += "]\n";
    return out;
}
