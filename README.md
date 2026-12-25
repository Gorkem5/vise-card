# vise-card

Converts fly-tying recipe cards between a few formats (plain text `.fly`, CSV,
Markdown, JSON) and checks that nothing gets lost on the way.

Work in progress.

## Build

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build
