#pragma once

#include <stdexcept>
#include <string>
#include <vector>

// data model for a fly pattern recipe card

struct Material {
    std::string slot;    // tail, body, rib, wing, hackle, head ...
    std::string item;    // what it is
    std::string detail;  // colour / size / whatever, may be empty

    bool operator==(const Material& o) const {
        return slot == o.slot && item == o.item && detail == o.detail;
    }
};

struct Hook {
    std::string style;  // "Streamer 2XL", "Dry fly"
    int size_min = 0;   // 0 = not given. Remember bigger number = smaller hook
    int size_max = 0;

    bool empty() const { return style.empty() && size_min == 0 && size_max == 0; }
    bool operator==(const Hook& o) const {
        return style == o.style && size_min == o.size_min && size_max == o.size_max;
    }
};

struct Pattern {
    std::string name;
    std::vector<std::string> aka;
    std::string type;        // dry, wet, nymph, streamer ...
    std::string originator;
    Hook hook;
    std::string thread;
    std::vector<Material> materials;
    std::vector<std::string> steps;
    std::string notes;  // lines joined with \n, no blank lines

    bool operator==(const Pattern& o) const {
        return name == o.name && aka == o.aka && type == o.type && originator == o.originator &&
               hook == o.hook && thread == o.thread && materials == o.materials &&
               steps == o.steps && notes == o.notes;
    }
};

// thrown by all the readers. line is 1-based, 0 if it doesn't apply
class ParseError : public std::runtime_error {
public:
    ParseError(const std::string& msg, int line)
        : std::runtime_error(line > 0 ? "line " + std::to_string(line) + ": " + msg : msg),
          line_(line) {}
    int line() const { return line_; }

private:
    int line_;
};

// string helpers shared by the formats
std::string trim(const std::string& s);
std::string to_lower(std::string s);
std::vector<std::string> split(const std::string& s, char sep);
std::vector<std::string> split_lines(const std::string& text);

// "a | b \| c" -> {"a", "b | c"}: split on | that isn't escaped, trims the pieces.
// escape_field puts the backslashes in (for | and \)
std::vector<std::string> split_fields(const std::string& s);
std::string escape_field(const std::string& s);

// "3. foo" -> "foo", false if the line doesn't start with a step number
bool strip_step_number(const std::string& t, std::string& rest);

// "Streamer 2XL, 4-10" <-> Hook
Hook parse_hook(const std::string& text);
std::string format_hook(const Hook& h);

// aka list as "a; b; c"
std::vector<std::string> parse_aka(const std::string& text);
std::string join_aka(const std::vector<std::string>& aka);

// clean up whitespace so equal patterns compare equal
std::string normalize_notes(const std::string& notes);
