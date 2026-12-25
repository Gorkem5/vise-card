#pragma once

#include <string>
#include <vector>

#include "pattern.hpp"

enum class Format { Fly, Csv, Md, Json };

const char* format_name(Format f);
bool format_from_name(const std::string& name, Format& out);
bool format_from_path(const std::string& path, Format& out);  // by extension

// json can be written but not read, read_patterns throws for it
std::vector<Pattern> read_patterns(const std::string& text, Format f);
std::string write_patterns(const std::vector<Pattern>& patterns, Format f);

std::string read_text_file(const std::string& path);  // throws std::runtime_error
void write_text_file(const std::string& path, const std::string& text);
