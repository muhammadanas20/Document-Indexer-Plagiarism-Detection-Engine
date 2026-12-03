# Document Indexer & Plagiarism Detection Engine

A small C++17 project for the Data Structures course (CL-2001).
It reads a folder of code/text files, builds a word index, and finds copied files
using rolling-hash fingerprints and KMP string matching.

Plain, normal C++ only: `vector`, `map`, `unordered_map`, `queue`,
`priority_queue`, `sort`. No tricky custom classes.

---

## Quick start (3 commands)

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Isrc src/main.cpp -o plag-detect
./plag-detect samples/students                  # interactive menu
./plag-detect samples/students --eval           # full report, no typing
```

Or use the helper script — it builds and runs for you:

```sh
./run.sh              # build + interactive menu
./run.sh --eval       # build + full evaluation report
./run.sh --test       # build + run all 82 automated tests
./run.sh some/folder  # run on your own folder of files
```

CMake also works: `cmake -S . -B build && cmake --build build`.

---

## What it does

| Step | Action |
| --- | --- |
| 1 | Loads every `.cpp .h .c .txt .md` file in a folder (max 2 MB each) |
| 2 | Tokenizes: lowercase words, strips `//` and `/* */` comments, keeps line numbers |
| 3 | Builds an inverted index: word → files that contain it |
| 4 | Fingerprints each file with rolling hashes over 5-word windows |
| 5 | Compares all pairs (Jaccard score) and verifies copied lines with KMP |
| 6 | Ranks pairs, shows Top-K, and groups copiers with BFS |

## Presentation

A 10-slide deck is ready for the demo/viva:
[Document Indexer & Plagiarism Detection Engine — Google Slides](https://docs.google.com/presentation/d/18p410ybi6h2ShXdBSZW3HnJtMsrUPBTjghGFVeLAOYI/edit)

## Menu options

| Option | Action |
| --- | --- |
| 1 | Load folder & build index |
| 2 | Show corpus statistics |
| 3 | Search a word (hash table) |
| 4 | Search a phrase (KMP) |
| 5 | Detect plagiarism (all pairs) |
| 6 | Show Top-K matches (`priority_queue`) |
| 7 | Leaderboard (sorted by score) |
| 8 | Copied clusters (BFS) |
| 9 | Vocabulary / binary search |
| 10 | Full evaluation report |
| 0 | Exit |

## Verdict bands

| Jaccard score | Verdict | Meaning |
| --- | --- | --- |
| ≥ 0.75 | CRITICAL | Near-verbatim copy |
| 0.40 – 0.74 | HIGH | Heavy copying (often renamed functions) |
| 0.20 – 0.39 | MEDIUM | Large shared blocks |
| 0.08 – 0.19 | LOW | Small overlap, check the KMP spans |
| < 0.08 | — | Not reported |

---

## Results on the sample data

6 files, 523 words, 15 pairs checked, 6 pairs flagged, **0 false positives**:

| Pair | Score | Verdict | What happened |
| --- | --- | --- | --- |
| `ali.cpp` / `faisal.cpp` | 1.000 | CRITICAL | identical file, lines 1–32 |
| `ali.cpp` / `bilal.cpp` | 0.444 | HIGH | renamed copy, 76 words shared |
| `faisal.cpp` / `bilal.cpp` | 0.444 | HIGH | renamed copy, 76 words shared |
| `ali.cpp` / `hamza.cpp` | 0.302 | MEDIUM | partial copy, lines 1–17 |
| `faisal.cpp` / `hamza.cpp` | 0.302 | MEDIUM | partial copy, lines 1–17 |
| `bilal.cpp` / `hamza.cpp` | 0.167 | LOW | small overlap, 2 spans |

`sara.cpp` and `zainab.txt` are independent and are correctly never flagged.
Running `--eval` also prints the sensitivity table (k = 3…7), the hash-table
load factor, the vocabulary size and a Brute Force / KMP / Rabin-Karp benchmark.

## Tests

82 automated checks, all passing:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Isrc -DSAMPLES_DIR='"samples/students"' \
    tests/test_all.cpp -o test_all && ./test_all
```

---

## Files

| Path | What it is |
| --- | --- |
| `src/ds.h` | `Document` struct, occurrence, `PairResult`, small helpers |
| `src/algorithms.h` | Brute Force, KMP, Rabin-Karp string search + binary search |
| `src/engine.h` | Tokenizer, loader, inverted index, fingerprints, Jaccard, KMP verify, evaluation |
| `src/main.cpp` | Interactive menu + `--eval` mode |
| `tests/test_all.cpp` | 82 automated checks |
| `samples/students/` | 6 sample submissions (verbatim, renamed, partial, 2 independent) |
| `run.sh` | Build-and-run helper |
| `docs/DEMO.md` | 5-minute demo script + viva questions |
| `Project-Report-Document-Indexer.pdf` | Project report |

## Complexity at a glance

| Part | Cost |
| --- | --- |
| Index build | O(N) over all words |
| Fingerprints | O(N) — one hash slide per word, O(1) each |
| Pair compare | O(F₁ + F₂) two-pointer scan over sorted fingerprints |
| KMP verify | O(n + m) per pair |
| All pairs | O(D² · F) for D documents |

---

*Data Structures — CL-2001. Built with `g++ -std=c++17`, no external libraries.*
