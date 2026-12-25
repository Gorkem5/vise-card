#include "check.hpp"
#include "cli.hpp"
#include "fly_format.hpp"
#include "shop.hpp"

static std::string ex(const char* name) { return std::string(EXAMPLES_DIR) + "/" + name; }

static Pattern make(const char* name, const char* hook, const char* thread) {
    Pattern p;
    p.name = name;
    p.hook = parse_hook(hook);
    p.thread = thread;
    return p;
}

TEST(shop_merges_hooks_and_sizes) {
    auto a = make("A", "Dry fly, 12-16", "black 8/0");
    auto b = make("B", "dry fly, 14-20", "Black 8/0");
    std::string s = shopping_list({a, b});
    CHECK(s.find("Dry fly  sizes 12-20  A, B") != std::string::npos);
    CHECK(s.find("black 8/0  x2  A, B") != std::string::npos);
}

TEST(shop_materials_by_item_and_detail) {
    auto a = make("A", "", "");
    auto b = make("B", "", "");
    a.materials = {{"body", "dubbing", "olive"}, {"thorax", "dubbing", "olive"}};
    b.materials = {{"body", "dubbing", "olive"}, {"body", "dubbing", "black"}};
    std::string s = shopping_list({a, b});
    // same item+detail listed twice in one pattern still counts that pattern once
    CHECK(s.find("dubbing (olive)  x2  A, B") != std::string::npos);
    CHECK(s.find("dubbing (black)  x1  B") != std::string::npos);
}

TEST(shop_nothing) { CHECK_EQ(shopping_list({}), std::string("nothing to buy\n")); }

TEST(shop_examples) {
    auto ps = parse_fly(read_file(ex("streamers.fly")));
    std::string s = shopping_list(ps);
    CHECK(s.find("Hooks\n") == 0);
    CHECK(s.find("bucktail (white)") != std::string::npos);
    CHECK(s.find("Streamer 2XL") != std::string::npos);
}

TEST(cli_shop) {
    std::ostringstream out, err;
    CHECK_EQ(run_cli({"shop", ex("trout.fly")}, out, err), 0);
    CHECK(out.str().find("Materials\n") != std::string::npos);
    std::ostringstream out2, err2;
    CHECK_EQ(run_cli({"shop"}, out2, err2), 2);
}
