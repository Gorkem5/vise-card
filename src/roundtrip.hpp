#pragma once

#include <string>
#include <vector>

#include "formats.hpp"
#include "pattern.hpp"

// human readable list of what differs, empty when a == b
std::vector<std::string> diff_patterns(const Pattern& a, const Pattern& b);

struct RoundtripResult {
    std::string label;                  // "fly", "csv", "csv>md>fly>csv" ...
    std::vector<std::string> problems;  // empty = ok
};

// pushes the patterns through every readable format and back
std::vector<RoundtripResult> roundtrip_check(const std::vector<Pattern>& patterns);
