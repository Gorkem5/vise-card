#pragma once

#include <string>
#include <vector>

#include "pattern.hpp"

// "what do I need to buy to tie all of these": hooks, threads and materials
// with the patterns that use them
std::string shopping_list(const std::vector<Pattern>& patterns);
