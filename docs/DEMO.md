# Demo & Viva Sheet

Everything you need for the presentation, in five minutes.

Slides: [Document Indexer & Plagiarism Detection Engine](https://docs.google.com/presentation/d/18p410ybi6h2ShXdBSZW3HnJtMsrUPBTjghGFVeLAOYI/edit)

---

## 1. Run it (30 seconds)

```sh
./run.sh --test     # 82/82 checks pass
./run.sh --eval     # full report, no typing needed
./run.sh            # interactive menu for the live demo
```

---

## 2. Talk track (5 minutes)

**Minute 1 — Problem.**
A teacher receives 100 submissions. Comparing every pair by hand is 4,950
comparisons. We need something that reads a folder once, indexes it, and ranks
the suspicious pairs.

**Minute 2 — Data structures.**
- `unordered_map<string, vector<Occurrence>>` → inverted index (word → files).
- `map<string,int>` → vocabulary, stays sorted A–Z for free.
- `vector` → documents, words, fingerprints.
- `priority_queue` → Top-K matches without sorting everything.
- `queue` + adjacency list → BFS to find copied clusters.
- `sort` + two pointers → pair ranking and fingerprint intersection.

**Minute 3 — The detection idea.**
Split each file into windows of `k = 5` words → hash each window → a file
becomes a sorted list of numbers, not a paragraph of text. Two files are similar
if their number lists overlap. Score = Jaccard = shared / total.

Because the hash slides in O(1) per word, fingerprints cost one pass per file.

**Minute 4 — Live demo.**
Pick option **5** (detect all pairs). Point at the top line:

```
ali.cpp / faisal.cpp    1.000   CRITICAL
   KMP match: lines 1-32 == lines 1-32
```

Then option **8** (clusters) to show BFS grouping `ali`, `faisal`, `bilal` into
one copied group. Then mention `sara.cpp` and `zainab.txt`: never flagged,
**0 false positives**.

**Minute 5 — Proof.**
- 6 pairs flagged, all real.
- Sensitivity table: the verbatim copy stays at 1.000 for every `k`; the renamed
  copy drops as `k` grows — that is why `k = 5` is the sweet spot.
- Benchmark: KMP beats Brute Force in character comparisons, Rabin-Karp makes
  the fewest comparisons but pays hashing cost.

---

## 3. Numbers to remember

| Question | Answer |
| --- | --- |
| Files / words / pairs | 6 / 523 / 15 |
| Pairs flagged | 6 (0 false positives) |
| Identical copy score | 1.000 — `ali.cpp` / `faisal.cpp` |
| Renamed copy score | 0.444 — `bilal.cpp` |
| Partial copy score | 0.302 — `hamza.cpp` |
| Independent files | `sara.cpp`, `zainab.txt` — never flagged |
| Window size used | `k = 5` words |
| Automated tests | 82 / 82 pass |

---

## 4. Likely viva questions

**Why hashing instead of comparing text directly?**
Comparing every pair word by word is O(D² · n). A rolling hash turns each file
into a short sorted list of integers, and comparing two lists is a linear
two-pointer scan.

**What does rolling mean?**
When the 5-word window slides by one, we drop the first word's hash and add the
new word's hash — O(1) instead of re-hashing 5 words.

**Why KMP after the score?**
The score says *how much* is copied; KMP says *exactly where*. It finds every
matching span in O(n + m) and never re-checks a character thanks to the LPS
(longest proper prefix = suffix) table.

**When would this fail?**
Renaming every variable and reordering lines lowers the score. Very small files
have short fingerprint lists, so one shared function can look like a high match.
The `k` sensitivity table shows this trade-off.

**Why `unordered_map` and not `map` for the index?**
Lookups are O(1) average instead of O(log n). The alphabetically sorted list is
kept separately in a `map`, so we get O(1) search *and* sorted output.

**Where is BFS used?**
A threshold (0.35) turns flagged pairs into edges; BFS walks the graph and each
connected component becomes one "copied cluster".

**Why `priority_queue` for Top-K?**
Sorting all pairs is O(P log P). A min-heap of size K gives the top K in
O(P log K) and is the standard way to answer "give me the worst 5".

**Complexity of the whole run?**
Load + tokenize O(N), fingerprints O(N), all pairs O(D² · F) where F is the
fingerprint list size, verification O(n + m) per flagged pair.

---

## 5. If something goes wrong in the demo

```sh
# rebuild from scratch
rm -f plag-detect test_all
./run.sh --test

# no compiler?
sudo apt install g++        # or use CMake: cmake -S . -B build && cmake --build build
```
