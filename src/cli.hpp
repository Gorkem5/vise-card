#pragma once

#include <iosfwd>
#include <string>
#include <vector>

// args without argv[0]. returns the process exit code.
int run_cli(const std::vector<std::string>& args, std::ostream& out, std::ostream& err);
