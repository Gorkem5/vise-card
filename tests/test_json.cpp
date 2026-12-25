#include "check.hpp"
#include "formats.hpp"
#include "json_format.hpp"

TEST(json_empty) { CHECK_EQ(write_json({}), std::string("[]\n")); }

TEST(json_escapes) {
    Pattern p;
    p.name = "Quote \"Q\" \\ tab\t";
    p.notes = "a\nb";
    std::string j = write_json({p});
    CHECK(j.find("\"name\": \"Quote \\\"Q\\\" \\\\ tab\\t\"") != std::string::npos);
    CHECK(j.find("\"notes\": [\n      \"a\",\n      \"b\"\n    ]") != std::string::npos);
    CHECK(j.find("\"aka\": []") != std::string::npos);
}

TEST(json_hook_and_materials) {
    Pattern p;
    p.name = "X";
    p.hook = parse_hook("Dry fly, 12-16");
    p.materials = {{"body", "dubbing", "olive"}};
    std::string j = write_json({p});
    CHECK(j.find("\"hook\": {\"style\": \"Dry fly\", \"size_min\": 12, \"size_max\": 16}") !=
          std::string::npos);
    CHECK(j.find("{\"slot\": \"body\", \"item\": \"dubbing\", \"detail\": \"olive\"}") !=
          std::string::npos);
}

TEST(formats_by_name_and_path) {
    Format f;
    CHECK(format_from_name("MD", f) && f == Format::Md);
    CHECK(format_from_name("markdown", f) && f == Format::Md);
    CHECK(!format_from_name("xml", f));
    CHECK(format_from_path("cards/trout.fly", f) && f == Format::Fly);
    CHECK(format_from_path("a.b/out.csv", f) && f == Format::Csv);
    CHECK(!format_from_path("noext", f));
    CHECK(!format_from_path("a.b/noext", f));
}

TEST(formats_json_is_write_only) {
    CHECK_THROWS(read_patterns("[]", Format::Json));
}
