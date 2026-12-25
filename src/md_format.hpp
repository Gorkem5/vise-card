#pragma once

#include <string>
#include <vector>

#include "pattern.hpp"

// Markdown cards: "## Name", bullet list of "**Key:** value", then
// "### Materials" (table), "### Steps" (numbered list), "### Notes".
std::vector<Pattern> parse_md(const std::string& text);
std::string write_md(const std::vector<Pattern>& patterns);
