#include "check.hpp"
#include "csv_format.hpp"
#include "fly_format.hpp"

static Pattern sample() {
    Pattern p;
    p.name = "Test, \"quoted\" fly";
    p.aka = {"TQF", "the other one"};
    p.type = "dry";
    p.originator = "Someone";
    p.hook = parse_hook("Dry fly, 12-16");
    p.thread = "black 8/0";
    p.materials = {{"body", "dubbing, fine", "olive"}, {"wing", "CDC", ""}};
    p.steps = {"first", "second, with comma", "third \"quoted\""};
    p.notes = "line one\nline two";
    return p;
}

TEST(csv_rows_quoting) {
    auto rows = parse_csv_rows("a,\"b,c\",\"d \"\"e\"\" f\"\n1,2,3\n");
    CHECK_EQ(rows.size(), 2u);
    CHECK_EQ(rows[0].size(), 3u);
    CHECK_EQ(rows[0][1], std::string("b,c"));
    CHECK_EQ(rows[0][2], std::string("d \"e\" f"));
}

TEST(csv_rows_newline_in_quotes_and_crlf) {
    auto rows = parse_csv_rows("a,\"x\ny\"\r\nb,c\r\n\r\n");
    CHECK_EQ(rows.size(), 2u);
    CHECK_EQ(rows[0][1], std::string("x\ny"));
    CHECK_EQ(rows[1][0], std::string("b"));
}

TEST(csv_rows_no_trailing_newline) {
    auto rows = parse_csv_rows("a,b\nc,d");
    CHECK_EQ(rows.size(), 2u);
    CHECK_EQ(rows[1][1], std::string("d"));
}

TEST(csv_unterminated_quote) { CHECK_THROWS(parse_csv_rows("a,\"b\n")); }

TEST(csv_roundtrip_single) {
    Pattern p = sample();
    auto back = parse_csv(write_csv({p}));
    CHECK_EQ(back.size(), 1u);
    CHECK(back[0] == p);
}

TEST(csv_bad_header) {
    CHECK_THROWS(parse_csv("name,thing\nfoo,bar\n"));
}

TEST(csv_bom_and_header_case) {
    auto ps = parse_csv("\xEF\xBB\xBFPattern,Kind,Field,Value,Detail\nx,pattern,,X,\n");
    CHECK_EQ(ps.size(), 1u);
    CHECK_EQ(ps[0].name, std::string("X"));
}

TEST(csv_unknown_kind) {
    CHECK_THROWS(parse_csv("pattern,kind,field,value,detail\nx,wat,,X,\n"));
    CHECK_THROWS(parse_csv("pattern,kind,field,value,detail\nx,info,,X,\n"));
}

TEST(csv_error_line_after_multiline_cell) {
    const char* text =
        "pattern,kind,field,value,detail\n"
        "x,pattern,,X,\n"
        "x,note,,\"two\nlines\",\n"
        "x,wat,,oops,\n";
    try {
        parse_csv(text);
        CHECK(false);
    } catch (const ParseError& e) {
        CHECK_EQ(e.line(), 5);
    }
}

TEST(csv_too_many_columns) {
    // unquoted comma in the item
    CHECK_THROWS(parse_csv("pattern,kind,field,value,detail\n"
                           "x,pattern,,X,\n"
                           "x,material,body,dubbing, fine,olive\n"));
    // trailing empty cells are fine
    CHECK_EQ(parse_csv("pattern,kind,field,value,detail,\nx,pattern,,X,,\n").size(), 1u);
}

TEST(csv_empty) {
    CHECK_EQ(parse_csv("").size(), 0u);
    CHECK_EQ(parse_csv(write_csv({})).size(), 0u);
}

TEST(csv_examples_roundtrip_via_fly) {
    for (const char* f : {"streamers.fly", "trout.fly"}) {
        auto ps = parse_fly(read_file(std::string(EXAMPLES_DIR) + "/" + f));
        auto back = parse_csv(write_csv(ps));
        CHECK_EQ(ps.size(), back.size());
        for (size_t i = 0; i < ps.size() && i < back.size(); i++) CHECK(ps[i] == back[i]);
    }
}
