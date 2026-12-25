#include "shop.hpp"

#include <algorithm>
#include <map>

namespace {

struct Entry {
    std::string label;
    std::vector<std::string> patterns;  // distinct, in the order seen
    int size_min = 0, size_max = 0;     // only used for hooks

    void add_pattern(const std::string& name) {
        if (std::find(patterns.begin(), patterns.end(), name) == patterns.end())
            patterns.push_back(name);
    }
};

using Table = std::map<std::string, Entry>;  // key = lowercase label, so sorted

Entry& slot(Table& t, const std::string& label) {
    auto& e = t[to_lower(label)];
    if (e.label.empty()) e.label = label;
    return e;
}

std::string join(const std::vector<std::string>& v) {
    std::string out;
    for (size_t i = 0; i < v.size(); i++) out += (i ? ", " : "") + v[i];
    return out;
}

void print_table(std::string& out, const char* title, const Table& t, bool with_sizes) {
    if (t.empty()) return;
    size_t w = 0;
    for (auto& kv : t) {
        std::string label = kv.second.label;
        w = std::max(w, label.size());
    }
    out += std::string(title) + "\n";
    for (auto& kv : t) {
        const Entry& e = kv.second;
        out += "  " + e.label + std::string(w - e.label.size(), ' ') + "  ";
        if (with_sizes) {
            Hook h;
            h.size_min = e.size_min;
            h.size_max = e.size_max;
            std::string sizes = format_hook(h);
            out += (sizes.empty() ? "" : "sizes " + sizes + "  ");
        } else {
            out += "x" + std::to_string(e.patterns.size()) + "  ";
        }
        out += join(e.patterns) + "\n";
    }
    out += "\n";
}

}  // namespace

std::string shopping_list(const std::vector<Pattern>& patterns) {
    Table hooks, threads, mats;

    for (auto& p : patterns) {
        if (!p.hook.style.empty()) {
            Entry& e = slot(hooks, p.hook.style);
            e.add_pattern(p.name);
            if (p.hook.size_min > 0) {
                e.size_min = e.size_min ? std::min(e.size_min, p.hook.size_min) : p.hook.size_min;
                e.size_max = std::max(e.size_max, p.hook.size_max);
            }
        }
        if (!p.thread.empty()) slot(threads, p.thread).add_pattern(p.name);
        for (auto& m : p.materials) {
            std::string label = m.item;
            if (!m.detail.empty()) label += " (" + m.detail + ")";
            slot(mats, label).add_pattern(p.name);
        }
    }

    std::string out;
    print_table(out, "Hooks", hooks, true);
    print_table(out, "Threads", threads, false);
    print_table(out, "Materials", mats, false);
    if (out.empty()) return "nothing to buy\n";
    out.pop_back();  // last blank line
    return out;
}
