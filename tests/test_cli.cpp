#include <filesystem>

#include "check.hpp"
#include "cli.hpp"
#include "fly_format.hpp"
#include "formats.hpp"

namespace fs = std::filesystem;

static std::string ex(const char* name) { return std::string(EXAMPLES_DIR) + "/" + name; }

static std::string tmp_path(const char* name) {
    fs::path dir = fs::temp_directory_path() / "vise-card-tests";
    fs::create_directories(dir);
    return (dir / name).string();
}

static int run(std::vector<std::string> args, std::string& out, std::string& err) {
    std::ostringstream o, e;
    int rc = run_cli(args, o, e);
    out = o.str();
    err = e.str();
    return rc;
}

TEST(cli_convert_to_stdout) {
    std::string out, err;
    CHECK_EQ(run({"convert", ex("trout.fly"), "--to", "json"}, out, err), 0);
    CHECK(out.find("\"name\": \"Elk Hair Caddis\"") != std::string::npos);
    CHECK_EQ(err, std::string(""));
}

TEST(cli_convert_file_by_extension) {
    std::string out, err;
    std::string csv = tmp_path("trout.csv");
    CHECK_EQ(run({"convert", ex("trout.fly"), "-o", csv}, out, err), 0);
    auto orig = parse_fly(read_file(ex("trout.fly")));
    auto back = read_patterns(read_file(csv), Format::Csv);
    CHECK_EQ(orig.size(), back.size());
    for (size_t i = 0; i < orig.size() && i < back.size(); i++) CHECK(orig[i] == back[i]);
}

TEST(cli_convert_several_inputs) {
    std::string out, err;
    CHECK_EQ(run({"convert", ex("trout.fly"), ex("streamers.fly"), "--to", "fly"}, out, err), 0);
    auto all = parse_fly(out);
    CHECK_EQ(all.size(), parse_fly(read_file(ex("trout.fly"))).size() +
                             parse_fly(read_file(ex("streamers.fly"))).size());
}

TEST(cli_convert_errors) {
    std::string out, err;
    CHECK_EQ(run({"convert", ex("trout.fly")}, out, err), 2);  // no --to
    CHECK_EQ(run({"convert", ex("trout.fly"), "--to", "xml"}, out, err), 2);
    CHECK_EQ(run({"convert", "--to", "csv"}, out, err), 2);
    CHECK_EQ(run({"convert", "nothing.txt", "--to", "csv"}, out, err), 1);
    CHECK_EQ(run({"convert", ex("trout.fly"), "--bogus"}, out, err), 2);
    CHECK_EQ(run({"convert", ex("trout.fly"), "--to"}, out, err), 2);
    CHECK_EQ(run({"convert", "does-not-exist.fly", "--to", "csv"}, out, err), 1);
    CHECK(err.find("does-not-exist.fly") != std::string::npos);
}

TEST(cli_from_override) {
    std::string txt = tmp_path("card.txt");
    write_text_file(txt, read_file(ex("trout.fly")));
    std::string out, err;
    CHECK_EQ(run({"convert", txt, "--to", "csv"}, out, err), 1);  // unknown extension
    CHECK_EQ(run({"convert", txt, "--from", "fly", "--to", "csv"}, out, err), 0);
    CHECK(out.find("Elk Hair Caddis,pattern") != std::string::npos);
}

TEST(cli_empty_input_warns) {
    std::string empty = tmp_path("empty.fly");
    write_text_file(empty, "\n");
    std::string out, err;
    CHECK_EQ(run({"convert", empty, "--to", "md"}, out, err), 0);
    CHECK(err.find("warning") != std::string::npos);
}

TEST(cli_parse_error_names_file) {
    std::string bad = tmp_path("bad.fly");
    write_text_file(bad, "# A\nwhat: nope\n");
    std::string out, err;
    CHECK_EQ(run({"convert", bad, "--to", "csv"}, out, err), 1);
    CHECK(err.find("bad.fly") != std::string::npos);
    CHECK(err.find("line 2") != std::string::npos);
}

TEST(cli_list) {
    std::string out, err;
    CHECK_EQ(run({"list", ex("streamers.fly")}, out, err), 0);
    CHECK(out.find("Woolly Bugger") != std::string::npos);
    CHECK(out.find("Streamer 2XL, 4-10") != std::string::npos);
    // columns line up: every line has the hook at the same offset
    auto lines = split_lines(out);
    CHECK(lines.size() >= 3);
    size_t col = lines[0].find("Streamer");
    CHECK(col != std::string::npos);
    CHECK_EQ(lines[1].find("Streamer"), col);
}

TEST(cli_help_and_unknown) {
    std::string out, err;
    CHECK_EQ(run({"help"}, out, err), 0);
    CHECK(out.find("usage:") != std::string::npos);
    CHECK_EQ(run({}, out, err), 2);
    CHECK_EQ(run({"frobnicate"}, out, err), 2);
}
