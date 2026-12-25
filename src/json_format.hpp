#pragma once

#include <string>
#include <vector>

#include "pattern.hpp"

// write only, there is no reader (yet?)
std::string write_json(const std::vector<Pattern>& patterns);
