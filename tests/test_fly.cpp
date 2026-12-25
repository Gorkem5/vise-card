#include "check.hpp"
#include "fly_format.hpp"

static const char* kSmall =
    "# Zebra Midge\n"
    "type: nymph\n"
    "hook: Scud/Midge, 16-22\n"
    "thread: black 8/0\n"
    "\n"
    "materials:\n"
    "  bead | brass bead | black nickel\n"
    "  body | thread\n"
    "\n"
    "steps:\n"
    "  1. Mount the bead.\n"
    "  2. Wrap a thin body\n"
    "     and rib it.\n";

TEST(fly_parse_basic) {
    auto ps = parse_fly(kSmall);
    CHECK_EQ(ps.size(), 1u);
    const Pattern& p = ps[0];
    CHECK_EQ(p.name, std::string("Zebra Midge"));
    CHECK_EQ(p.type, std::string("nymph"));
    CHECK_EQ(p.hook.style, std::string("Scud/Midge"));
    CHECK_EQ(p.hook.size_min, 16);
    CHECK_EQ(p.hook.size_max, 22);
    CHECK_EQ(p.materials.size(), 2u);
    CHECK_EQ(p.materials[0].detail, std::string("black nickel"));
    CHECK_EQ(p.materials[1].detail, std::string(""));
    CHECK_EQ(p.steps.size(), 2u);
    CHECK_EQ(p.steps[1], std::string("Wrap a thin body and rib it."));
}

TEST(fly_parse_errors_have_line_numbers) {
    try {
        parse_fly("# A\ntype: dry\nfoo: bar\n");
        CHECK(false);
    } catch (const ParseError& e) {
        CHECK_EQ(e.line(), 3);
    }
    CHECK_THROWS(parse_fly("type: dry\n"));
    CHECK_THROWS(parse_fly("# A\nmaterials:\n  just one field\n"));
    CHECK_THROWS(parse_fly("#\n"));
}

TEST(fly_duplicate_key) {
    CHECK_THROWS(parse_fly("# A\nhook: 12\nhook: 14\n"));
    // same key in two different patterns is fine
    CHECK_EQ(parse_fly("# A\nhook: 12\n# B\nhook: 14\n").size(), 2u);
}

TEST(fly_crlf) {
    auto ps = parse_fly("# A\r\ntype: dry\r\n\r\nsteps:\r\n  1. one\r\n  2. two\r\n");
    CHECK_EQ(ps.size(), 1u);
    CHECK_EQ(ps[0].type, std::string("dry"));
    CHECK_EQ(ps[0].steps.size(), 2u);
}

TEST(fly_steps_starting_with_numbers) {
    auto ps = parse_fly("# A\nsteps:\n  1. Tie in\n     1.5 mm tungsten bead\n  2. 2 mm foam\n");
    CHECK_EQ(ps[0].steps.size(), 2u);
    CHECK_EQ(ps[0].steps[0], std::string("Tie in 1.5 mm tungsten bead"));
    CHECK_EQ(ps[0].steps[1], std::string("2 mm foam"));
}

TEST(fly_empty_input) {
    CHECK_EQ(parse_fly("").size(), 0u);
    CHECK_EQ(parse_fly("\n\n  \n").size(), 0u);
}

TEST(fly_multiple_patterns) {
    auto ps = parse_fly("# A\ntype: dry\n\n# B\ntype: wet\n");
    CHECK_EQ(ps.size(), 2u);
    CHECK_EQ(ps[1].name, std::string("B"));
    CHECK_EQ(ps[1].type, std::string("wet"));
}

TEST(fly_pipe_escape) {
    Pattern p;
    p.name = "Odd";
    p.materials.push_back({"body", "wool | yarn", "back\\slash"});
    auto back = parse_fly(write_fly({p}));
    CHECK_EQ(back.size(), 1u);
    CHECK(back[0] == p);
}

TEST(fly_hook_forms) {
    CHECK_EQ(parse_hook("Dry fly, #12-#16").size_min, 12);
    CHECK_EQ(parse_hook("Dry fly, size 14").size_max, 14);
    Hook h = parse_hook("16-12");
    CHECK_EQ(h.size_min, 12);
    CHECK_EQ(h.size_max, 16);
    CHECK_EQ(h.style, std::string(""));
    CHECK_EQ(parse_hook("Tiemco 5262").size_min, 0);
    CHECK_EQ(format_hook(parse_hook("Dry fly, #12-#16")), std::string("Dry fly, 12-16"));
}

TEST(fly_write_is_stable) {
    auto once = write_fly(parse_fly(kSmall));
    auto twice = write_fly(parse_fly(once));
    CHECK_EQ(once, twice);
}

TEST(fly_examples_roundtrip) {
    for (const char* f : {"streamers.fly", "trout.fly"}) {
        auto ps = parse_fly(read_file(std::string(EXAMPLES_DIR) + "/" + f));
        CHECK(ps.size() >= 3);
        auto back = parse_fly(write_fly(ps));
        CHECK_EQ(ps.size(), back.size());
        for (size_t i = 0; i < ps.size() && i < back.size(); i++) CHECK(ps[i] == back[i]);
    }
}
