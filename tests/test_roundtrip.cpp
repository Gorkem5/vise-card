#include "check.hpp"
#include "cli.hpp"
#include "fly_format.hpp"
#include "roundtrip.hpp"

static std::string ex(const char* name) { return std::string(EXAMPLES_DIR) + "/" + name; }

TEST(diff_identical_is_empty) {
    auto ps = parse_fly(read_file(ex("trout.fly")));
    CHECK(diff_patterns(ps[0], ps[0]).empty());
}

TEST(diff_reports_fields) {
    Pattern a, b;
    a.name = b.name = "X";
    a.type = "dry";
    b.type = "wet";
    a.materials = {{"body", "wool", ""}};
    b.materials = {{"body", "yarn", ""}};
    a.steps = {"one"};
    b.steps = {"one", "two"};
    auto d = diff_patterns(a, b);
    CHECK_EQ(d.size(), 3u);
    CHECK(d[0].find("type") != std::string::npos);
    CHECK(d[1].find("materials[0].item") != std::string::npos);
    CHECK(d[2].find("step count 1 became 2") != std::string::npos);
}

TEST(roundtrip_examples_are_clean) {
    for (const char* f : {"streamers.fly", "trout.fly", "awkward.fly"}) {
        auto ps = parse_fly(read_file(ex(f)));
        auto results = roundtrip_check(ps);
        CHECK_EQ(results.size(), 4u);
        for (auto& r : results) {
            for (auto& p : r.problems) std::cerr << "  " << f << " " << r.label << ": " << p << "\n";
            CHECK(r.problems.empty());
        }
    }
}

TEST(roundtrip_catches_lossy_aka) {
    // ';' is the separator in fly/md, so this name can't survive
    Pattern p;
    p.name = "Odd";
    p.aka = {"one; two"};
    bool any = false;
    for (auto& r : roundtrip_check({p}))
        if (!r.problems.empty()) any = true;
    CHECK(any);
}

TEST(cli_roundtrip_exit_codes) {
    std::ostringstream out, err;
    CHECK_EQ(run_cli({"roundtrip", ex("trout.fly"), ex("streamers.fly")}, out, err), 0);
    CHECK(out.str().find("csv>md>fly>csv") != std::string::npos);
    CHECK(out.str().find("FAILED") == std::string::npos);

    std::ostringstream out2, err2;
    CHECK_EQ(run_cli({"roundtrip"}, out2, err2), 2);
}
