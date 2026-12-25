#pragma once

#include <string>
#include <vector>

#include "pattern.hpp"

std::vector<Pattern> parse_fly(const std::string& text);
std::string write_fly(const std::vector<Pattern>& patterns);
