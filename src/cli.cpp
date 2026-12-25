#include "cli.hpp"

#include <algorithm>
#include <iostream>

#include "formats.hpp"
#include "roundtrip.hpp"
#include "shop.hpp"

namespace {

const char* kUsage =
    "usage: vise-card <command> [options]\n"
    "\n"
    "commands:\n"
    "  convert <input...> [--from FMT] [--to FMT] [-o FILE]\n"
    "      convert recipe cards. formats: fly, csv, md, json (json is output only).\n"
    "      format is guessed from the file extension. without -o (or with -o -)\n"
    "      the result goes to stdout and --to is required.\n"
    "  list <input...>\n"
    "      one line per pattern\n"
    "  roundtrip <input...>\n"
    "      push every pattern through fly, csv and markdown and back, report differences.\n"
    "      exit code 1 if anything changed.\n"
    "  shop <input...>\n"
    "      hooks, threads and materials needed for all the patterns, with who uses what\n"
    "  help\n";

struct Args {
    std::vector<std::string> positional;
    std::string from, to, output;
};

// returns false and fills err_msg on bad options
bool parse_args(const std::vector<std::string>& args, size_t start, Args& a, std::string& err_msg) {
    for (size_t i = start; i < args.size(); i++) {
        const std::string& s = args[i];
        auto value = [&](std::string& dst) {
            if (i + 1 >= args.size()) {
                err_msg = "missing value for " + s;
                return false;
            }
            dst = args[++i];
            return true;
        };
        if (s == "--from") {
            if (!value(a.from)) return false;
        } else if (s == "--to") {
            if (!value(a.to)) return false;
        } else if (s == "-o" || s == "--output") {
            if (!value(a.output)) return false;
        } else if (s.size() > 1 && s[0] == '-') {
            err_msg = "unknown option " + s;
            return false;
        } else {
            a.positional.push_back(s);
        }
    }
    return true;
}

bool load_file(const std::string& path, const std::string& from_opt, std::vector<Pattern>& into,
               std::ostream& err) {
    Format f;
    if (!from_opt.empty()) {
        if (!format_from_name(from_opt, f)) {
            err << "unknown format '" << from_opt << "'\n";
            return false;
        }
    } else if (!format_from_path(path, f)) {
        err << path << ": can't tell the format from the extension, use --from\n";
        return false;
    }
    try {
        auto ps = read_patterns(read_text_file(path), f);
        into.insert(into.end(), ps.begin(), ps.end());
    } catch (const std::exception& e) {
        err << path << ": " << e.what() << "\n";
        return false;
    }
    return true;
}

int cmd_convert(const Args& a, std::ostream& out, std::ostream& err) {
    if (a.positional.empty()) {
        err << "convert: no input files\n";
        return 2;
    }
    Format to;
    bool to_stdout = a.output.empty() || a.output == "-";
    if (!a.to.empty()) {
        if (!format_from_name(a.to, to)) {
            err << "unknown format '" << a.to << "'\n";
            return 2;
        }
    } else if (to_stdout || !format_from_path(a.output, to)) {
        err << "convert: can't tell the output format, use --to\n";
        return 2;
    }

    std::vector<Pattern> all;
    for (auto& path : a.positional)
        if (!load_file(path, a.from, all, err)) return 1;
    if (all.empty()) err << "warning: no patterns found in the input\n";

    std::string text = write_patterns(all, to);
    if (to_stdout) {
        out << text;
    } else {
        try {
            write_text_file(a.output, text);
        } catch (const std::exception& e) {
            err << e.what() << "\n";
            return 1;
        }
        err << "wrote " << all.size() << " pattern(s) to " << a.output << "\n";
    }
    return 0;
}

int cmd_list(const Args& a, std::ostream& out, std::ostream& err) {
    if (a.positional.empty()) {
        err << "list: no input files\n";
        return 2;
    }
    std::vector<Pattern> all;
    for (auto& path : a.positional)
        if (!load_file(path, a.from, all, err)) return 1;

    size_t w_name = 0, w_type = 0, w_hook = 0;
    for (auto& p : all) {
        w_name = std::max(w_name, p.name.size());
        w_type = std::max(w_type, std::max<size_t>(p.type.size(), 1));
        w_hook = std::max(w_hook, std::max<size_t>(format_hook(p.hook).size(), 1));
    }
    auto pad = [](std::string s, size_t w) { return s + std::string(w - s.size(), ' '); };
    for (auto& p : all) {
        out << pad(p.name, w_name) << "  ";
        out << pad(p.type.empty() ? "-" : p.type, w_type) << "  ";
        out << pad(p.hook.empty() ? "-" : format_hook(p.hook), w_hook) << "  ";
        out << p.materials.size() << " materials, " << p.steps.size() << " steps\n";
    }
    return 0;
}

int cmd_shop(const Args& a, std::ostream& out, std::ostream& err) {
    if (a.positional.empty()) {
        err << "shop: no input files\n";
        return 2;
    }
    std::vector<Pattern> all;
    for (auto& path : a.positional)
        if (!load_file(path, a.from, all, err)) return 1;
    out << shopping_list(all);
    return 0;
}

int cmd_roundtrip(const Args& a, std::ostream& out, std::ostream& err) {
    if (a.positional.empty()) {
        err << "roundtrip: no input files\n";
        return 2;
    }
    bool all_ok = true;
    for (auto& path : a.positional) {
        std::vector<Pattern> ps;
        if (!load_file(path, a.from, ps, err)) return 1;
        out << path << " (" << ps.size() << " patterns)\n";
        for (auto& r : roundtrip_check(ps)) {
            out << "  " << r.label << std::string(16 - std::min<size_t>(r.label.size(), 15), ' ')
                << (r.problems.empty() ? "ok" : "FAILED") << "\n";
            for (auto& p : r.problems) out << "      " << p << "\n";
            if (!r.problems.empty()) all_ok = false;
        }
    }
    return all_ok ? 0 : 1;
}

}  // namespace

int run_cli(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    if (args.empty() || args[0] == "help" || args[0] == "--help" || args[0] == "-h") {
        (args.empty() ? err : out) << kUsage;
        return args.empty() ? 2 : 0;
    }
    Args a;
    std::string msg;
    if (!parse_args(args, 1, a, msg)) {
        err << args[0] << ": " << msg << "\n";
        return 2;
    }
    if (args[0] == "convert") return cmd_convert(a, out, err);
    if (args[0] == "list") return cmd_list(a, out, err);
    if (args[0] == "roundtrip") return cmd_roundtrip(a, out, err);
    if (args[0] == "shop") return cmd_shop(a, out, err);
    err << "unknown command '" << args[0] << "'\n" << kUsage;
    return 2;
}
