#include "roundtrip.hpp"

namespace {

std::string q(const std::string& s) { return "\"" + s + "\""; }

void cmp(std::vector<std::string>& out, const std::string& what, const std::string& a,
         const std::string& b) {
    if (a != b) out.push_back(what + ": " + q(a) + " became " + q(b));
}

// compare two lists of patterns, adds problems to out
void compare_lists(std::vector<std::string>& out, const std::vector<Pattern>& a,
                   const std::vector<Pattern>& b) {
    if (a.size() != b.size()) {
        out.push_back("pattern count " + std::to_string(a.size()) + " became " +
                      std::to_string(b.size()));
        return;
    }
    for (size_t i = 0; i < a.size(); i++)
        for (auto& d : diff_patterns(a[i], b[i])) out.push_back(a[i].name + ": " + d);
}

}  // namespace

std::vector<std::string> diff_patterns(const Pattern& a, const Pattern& b) {
    std::vector<std::string> d;
    cmp(d, "name", a.name, b.name);
    if (a.aka.size() != b.aka.size()) {
        d.push_back("aka count " + std::to_string(a.aka.size()) + " became " +
                    std::to_string(b.aka.size()));
    } else {
        for (size_t i = 0; i < a.aka.size(); i++)
            cmp(d, "aka[" + std::to_string(i) + "]", a.aka[i], b.aka[i]);
    }
    cmp(d, "type", a.type, b.type);
    cmp(d, "originator", a.originator, b.originator);
    cmp(d, "hook", format_hook(a.hook), format_hook(b.hook));
    cmp(d, "thread", a.thread, b.thread);

    if (a.materials.size() != b.materials.size()) {
        d.push_back("material count " + std::to_string(a.materials.size()) + " became " +
                    std::to_string(b.materials.size()));
    } else {
        for (size_t i = 0; i < a.materials.size(); i++) {
            std::string at = "materials[" + std::to_string(i) + "].";
            cmp(d, at + "slot", a.materials[i].slot, b.materials[i].slot);
            cmp(d, at + "item", a.materials[i].item, b.materials[i].item);
            cmp(d, at + "detail", a.materials[i].detail, b.materials[i].detail);
        }
    }
    if (a.steps.size() != b.steps.size()) {
        d.push_back("step count " + std::to_string(a.steps.size()) + " became " +
                    std::to_string(b.steps.size()));
    } else {
        for (size_t i = 0; i < a.steps.size(); i++)
            cmp(d, "steps[" + std::to_string(i) + "]", a.steps[i], b.steps[i]);
    }
    cmp(d, "notes", a.notes, b.notes);
    return d;
}

std::vector<RoundtripResult> roundtrip_check(const std::vector<Pattern>& patterns) {
    std::vector<RoundtripResult> results;
    const Format readable[] = {Format::Fly, Format::Csv, Format::Md};

    // each format on its own
    for (Format f : readable) {
        RoundtripResult r;
        r.label = format_name(f);
        try {
            std::string text = write_patterns(patterns, f);
            auto back = read_patterns(text, f);
            compare_lists(r.problems, patterns, back);
            if (write_patterns(back, f) != text) r.problems.push_back("writer output is not stable");
        } catch (const std::exception& e) {
            r.problems.push_back(std::string("could not read it back: ") + e.what());
        }
        results.push_back(r);
    }

    // and all of them one after the other
    {
        RoundtripResult r;
        r.label = "csv>md>fly>csv";
        try {
            auto cur = patterns;
            for (Format f : {Format::Csv, Format::Md, Format::Fly, Format::Csv})
                cur = read_patterns(write_patterns(cur, f), f);
            compare_lists(r.problems, patterns, cur);
        } catch (const std::exception& e) {
            r.problems.push_back(std::string("could not read it back: ") + e.what());
        }
        results.push_back(r);
    }
    return results;
}
