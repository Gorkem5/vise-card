#include "check.hpp"
#include "fly_format.hpp"
#include "md_format.hpp"

static Pattern sample() {
    Pattern p;
    p.name = "Griffith's Gnat";
    p.aka = {"Gnat"};
    p.type = "dry";
    p.originator = "George Griffith";
    p.hook = parse_hook("Dry fly, 18-22");
    p.thread = "black 8/0";
    p.materials = {{"body", "peacock herl", "natural"}, {"hackle", "grizzly hackle", ""}};
    p.steps = {"Tie in hackle.", "Wind herl.", "Palmer the hackle."};
    p.notes = "Cluster midge.\nTrim the bottom.";
    return p;
}

TEST(md_write_layout) {
    std::string md = write_md({sample()});
    CHECK(md.find("## Griffith's Gnat\n") == 0);
    CHECK(md.find("- **Hook:** Dry fly, 18-22\n") != std::string::npos);
    CHECK(md.find("| Slot | Material | Detail |\n|---|---|---|\n") != std::string::npos);
    CHECK(md.find("| hackle | grizzly hackle |  |\n") != std::string::npos);
    CHECK(md.find("2. Wind herl.\n") != std::string::npos);
}

TEST(md_roundtrip_single) {
    Pattern p = sample();
    auto back = parse_md(write_md({p}));
    CHECK_EQ(back.size(), 1u);
    CHECK(back[0] == p);
}

TEST(md_roundtrip_minimal_and_multiple) {
    Pattern a;
    a.name = "Bare";
    Pattern b = sample();
    auto back = parse_md(write_md({a, b, a}));
    CHECK_EQ(back.size(), 3u);
    CHECK(back[0] == a);
    CHECK(back[1] == b);
    CHECK(back[2] == a);
}

TEST(md_title_before_first_card) {
    auto ps = parse_md("# My fly box\n\n## One\n\n- **Type:** dry\n");
    CHECK_EQ(ps.size(), 1u);
    CHECK_EQ(ps[0].type, std::string("dry"));
}

TEST(md_errors) {
    CHECK_THROWS(parse_md("some text\n"));
    CHECK_THROWS(parse_md("## A\n\nrandom paragraph\n"));
    CHECK_THROWS(parse_md("## A\n\n- **Colour:** red\n"));
    CHECK_THROWS(parse_md("## A\n\n### Gear\n"));
    CHECK_THROWS(parse_md("## A\n\n### Materials\n\n| Slot | Material | Detail |\n| x | y | z |\n"));
}

TEST(md_pipes_and_backslashes_in_cells) {
    Pattern p;
    p.name = "Pipes";
    p.materials = {{"body", "floss | silk", "red \\ twisted"},
                   {"rib", "x|y", "ends with backslash \\"},
                   {"head", "|", "|"}};
    std::string md = write_md({p});
    CHECK(md.find("| body | floss \\| silk | red \\\\ twisted |") != std::string::npos);
    auto back = parse_md(md);
    CHECK_EQ(back.size(), 1u);
    CHECK(back[0] == p);
}

TEST(md_bad_cell_count_message) {
    try {
        parse_md("## A\n\n### Materials\n\n| Slot | Material | Detail |\n|---|---|---|\n| a | b |\n");
        CHECK(false);
    } catch (const ParseError& e) {
        CHECK(std::string(e.what()).find("found 2") != std::string::npos);
    }
}

TEST(md_examples_roundtrip_via_fly) {
    for (const char* f : {"streamers.fly", "trout.fly"}) {
        auto ps = parse_fly(read_file(std::string(EXAMPLES_DIR) + "/" + f));
        auto back = parse_md(write_md(ps));
        CHECK_EQ(ps.size(), back.size());
        for (size_t i = 0; i < ps.size() && i < back.size(); i++) CHECK(ps[i] == back[i]);
    }
}
