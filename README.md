# vise-card

Converts fly-tying recipe cards between a few formats and checks that nothing
gets lost on the way. Cards are kept in a small plain-text format (`.fly`), and
can be turned into CSV (for spreadsheets), Markdown (for a wiki or printing)
and JSON (for other tools). It can also read the CSV and Markdown versions
back, which is what the `roundtrip` command uses to check the writers.

There is also a `shop` command that adds up the hooks, threads and materials
for a bunch of patterns, so you know what to buy before a tying weekend.

C++17, CMake, no dependencies.

## Build

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build

The binary ends up in `build/vise-card`.

## Usage

    vise-card convert <input...> [--from FMT] [--to FMT] [-o FILE]
    vise-card list <input...>
    vise-card roundtrip <input...>
    vise-card shop <input...>

Formats are `fly`, `csv`, `md` and `json` (`json` is output only). They are
guessed from the file extension; use `--from` / `--to` when that doesn't work.
Without `-o` (or with `-o -`) the result goes to stdout. Several inputs are
merged into one output.

    $ vise-card convert examples/trout.fly -o trout.csv
    $ vise-card convert examples/trout.fly examples/streamers.fly --to md > box.md
    $ vise-card list examples/streamers.fly
    Woolly Bugger        streamer  Streamer 2XL, 4-10  5 materials, 6 steps
    Clouser Deep Minnow  streamer  Streamer 3XL, 2-8   5 materials, 5 steps
    Mickey Finn          streamer  Streamer 4XL, 6-10  5 materials, 0 steps

`roundtrip` pushes every pattern through fly, csv, markdown and a
csv>md>fly>csv chain, reads it back and reports every field that changed. Exit
code is 1 if something did:

    $ vise-card roundtrip examples/awkward.fly
    examples/awkward.fly (1 patterns)
      fly             ok
      csv             ok
      md              ok
      csv>md>fly>csv  ok

`shop` output looks like this (trimmed):

    Hooks
      Streamer 2XL  sizes 4-10  Woolly Bugger
    Threads
      black 6/0  x2  Woolly Bugger, Mickey Finn
    Materials
      chenille (olive, medium)  x1  Woolly Bugger

## The .fly format

    # Woolly Bugger
    aka: Wooly Bugger; Bugger
    type: streamer
    by: Russell Blessing
    hook: Streamer 2XL, 4-10
    thread: black 6/0

    materials:
      tail   | marabou       | black
      body   | chenille      | olive, medium

    steps:
      1. Crush the barb and mount the hook.
      2. Tie in the tail.

    notes:
      Anything you want to remember.

- `# Name` starts a card; a file can hold many.
- Header keys: `aka` (separated by `;`), `type`, `by`, `hook`, `thread`. All
  optional, each at most once per card.
- `hook:` is `style, size` or just a size. Sizes can be `12`, `#12`,
  `size 12`, `12-16` or `#12-#16`. Bigger number = smaller hook, as usual.
- Materials are `slot | item | detail`, detail is optional. Use `\|` and `\\`
  for a literal pipe or backslash.
- Steps are numbered lines; a line without a number continues the previous one.
- Blank lines are ignored everywhere, including inside notes.

The CSV layout is one row per fact (`pattern,kind,field,value,detail`), the
Markdown one is a `## Name` heading, a bullet list, a materials table and a
numbered list. Look at the output of `convert` for the details.

## Known limitations

- Hook sizes are plain numbers. Tube flies (mm) and fractions are not
  understood, they just end up as part of the style text (#10).
- `aka` names can't contain `;` and notes lose their blank lines. `roundtrip`
  will tell you about the first one.
- CSV steps are read in file order, the number column is ignored. If you sort
  the sheet, the steps move.
- In Markdown a note that is exactly `---` or starts with `## ` or `### ` is
  not safe.
- No JSON reader.
- No `check`/lint command yet (#9).
- Text is treated as bytes. UTF-8 passes through but nothing aligns by display
  width.

## License

MIT
