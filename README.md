# viable-scales

A small C++ program that prints a chart of every 7-note pitch set that has at
least one mode meeting a simple definition of a "viable" heptatonic scale. For each
set it gives the Forte set number, a scale name, and all seven modes with
their root seventh chords and generated mode names.

## What counts as a viable heptatonic scale

Each scale degree is measured in semitones above the root. A mode is viable when:

| Degree | Allowed values |
|---|---|
| 1 (root) | 0 |
| 2 | 1, 2 or 3 |
| 3 | 3 or 4 |
| 4 | 5 or 6 |
| 5 | 6, 7 or 8 |
| 6 | 8 or 9 |
| 7 | 10 or 11 |

The 1st, 3rd and 5th degrees also may not form a first-inversion major triad
(pitch set 0,3,8). Such a scale is classed as mis-rooted.

The definition is arbitrary, but it seems a useful one.

## Building and running

The program is a single file with no dependencies, and an Xcode project is included.
From the command line:

```sh
clang++ -std=c++17 -O2 -o viable-scales viable-scales/main.cpp
./viable-scales > chart.txt
```

## Reading the output

```
 2   7-34   -- melodic minor --
      1  023579E    mM7       melodic minor
      2  013579T    m7        phrygian M6
      3  024689E    M7+5      augmented M7
      4  024679T    7         lydian dominant
      5  024578T    7         mixolydian b13
      6  023568T    m7-5      locrian M2
      7  013468T X  m7-5
```

- **Header line:** the chart index, the Forte set number, the scale's name,
  and (for unnamed scales) a well-known scale it fits inside.
- **Mode lines:** the mode number, its pitch set, an `X` if the mode isn't
  viable, the seventh chord on the root, and a generated name if the mode is viable.
- **Pitch sets** use one character per pitch class: `0`–`9`, then `T` = 10, `E` = 11.

Scales are sorted by how many viable modes they have, most first.

## Forte numbers

Set numbers follow Allen Forte's *The Structure of Atonal Music* (1973):

- A `B` suffix marks the inverted form of a set class. A set in prime-form
  orientation (A) gets no suffix, and neither does a set that is the same
  when inverted (for example 7-35, the major scale).
- A `Z` marks a set class whose interval vector it shares with another,
  unrelated set class. The heptachord Z-pairs are 7-Z12/7-Z36, 7-Z17/7-Z37
  and 7-Z18/7-Z38.
- The prime forms in the table are Forte's own. For 7-Z18 and 7-20 they differ
  from Rahn's prime forms, which many newer textbooks use. The set numbers
  and A/B labels are the same under both conventions.

The printed labels have been checked against the music21 Forte tables.

## Write-up

A short paper describing the definition, the method, a results table and the complete program output is in
[docs/viable-scales.pdf](docs/viable-scales.pdf). The LaTeX source is
[docs/viable-scales.tex](docs/viable-scales.tex) (build with `tectonic docs/viable-scales.tex`).

## License

MIT — see [LICENSE](LICENSE).
