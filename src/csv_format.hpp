#pragma once

#include <string>
#include <vector>

#include "pattern.hpp"

// Layout: pattern,kind,field,value,detail  (one row per fact)
//   pattern  name of the pattern the row belongs to
//   kind     pattern | info | material | step | note
//   info     field = aka/type/by/hook/thread, value = text
//   material field = slot, value = item, detail = detail
//   step     field = step number (ignored when reading), value = text
//   note     value = one line of notes
std::vector<Pattern> parse_csv(const std::string& text);
std::string write_csv(const std::vector<Pattern>& patterns);

// exposed for tests
// row_lines (optional) gets the 1-based line each row starts on
std::vector<std::vector<std::string>> parse_csv_rows(const std::string& text,
                                                     std::vector<int>* row_lines = nullptr);
