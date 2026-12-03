#ifndef ENGINE_H
#define ENGINE_H

// =====================================================================
//  engine.h - the whole "thinking" part of the program, in 6 steps:
//
//  1. loadFolder()         read every file in a folder
//  2. tokenize()           turn text into lowercase words + line numbers
//  3. Index::build()       store word -> files  (unordered_map + map)
//  4. computeFingerprints() one rolling hash per window of 5 words
//  5. compareAll()         Jaccard score, then KMP check of the matches
//  6. findClusters()       BFS over the "similar files" graph
//
//  Everything below is plain C++: normal loops, normal containers,
//  small helper functions. Read it top to bottom.
// =====================================================================

#include <cctype>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <queue>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <algorithm>
using namespace std;

#include "algorithms.h"
#include "ds.h"

namespace fs = std::filesystem;

// ---------- Small formatting helpers ----------
inline string shortName(const string& path) {
    return fs::path(path).filename().string();
}

inline string formatFixed(double val, int decimals = 3) {
    ostringstream ss;
    ss << fixed << setprecision(decimals) << val;
    return ss.str();
}

inline string padRight(const string& s, int width) {
    if ((int)s.size() >= width) return s;
    return s + string(width - (int)s.size(), ' ');
}

inline const char* verdictLabel(double score) {
    if (score >= 0.75) return "CRITICAL";
    if (score >= 0.40) return "HIGH";
    if (score >= 0.20) return "MEDIUM";
    if (score >= 0.08) return "LOW";
    return "NONE";
}

inline double elapsedMs(clock_t start) {
    return 1000.0 * (double)(clock() - start) / (double)CLOCKS_PER_SEC;
}

// ---------- Tokenizer ----------
// Splits text into lowercase words. If stripComments is true,
// removes // and /* */ comments first (for .cpp/.h files).
inline void tokenize(const string& text, bool stripComments,
                     vector<string>& outWords, vector<int>& outLines) {
    outWords.clear();
    outLines.clear();
    string word;
    int line = 1;
    bool inBlock = false;
    int n = (int)text.size();

    for (int i = 0; i < n; i++) {
        char c = text[i];
        if (c == '\n') {
            if (!word.empty()) { outWords.push_back(word); outLines.push_back(line); word.clear(); }
            line++;
            continue;
        }
        if (stripComments) {
            if (inBlock) {
                if (c == '*' && i + 1 < n && text[i + 1] == '/') { inBlock = false; i++; }
                continue;
            }
            if (c == '/' && i + 1 < n && (text[i + 1] == '/' || text[i + 1] == '*')) {
                if (!word.empty()) { outWords.push_back(word); outLines.push_back(line); word.clear(); }
                if (text[i + 1] == '*') { inBlock = true; i++; }
                else { while (i + 1 < n && text[i + 1] != '\n') i++; }
                continue;
            }
        }
        if (isalnum((unsigned char)c) || c == '_') {
            word.push_back((char)tolower((unsigned char)c));
        } else if (!word.empty()) {
            outWords.push_back(word); outLines.push_back(line); word.clear();
        }
    }
    if (!word.empty()) { outWords.push_back(word); outLines.push_back(line); }
}

// ---------- Folder loader (uses std::filesystem) ----------
inline string getExtension(const string& path) {
    return fs::path(path).extension().string();
}

inline bool isCodeFile(const string& path) {
    string ext = getExtension(path);
    return ext == ".cpp" || ext == ".hpp" || ext == ".h" || ext == ".c" || ext == ".cc";
}

inline bool isSupportedFile(const string& path) {
    string ext = getExtension(path);
    return isCodeFile(path) || ext == ".txt" || ext == ".md";
}

inline bool loadFolder(const string& folder, vector<Document>& docs, string& error) {
    docs.clear();
    error.clear();
    const long long MAX_BYTES = 2 * 1024 * 1024;

    vector<string> files;
    error_code ec;
    if (!fs::exists(folder, ec) || !fs::is_directory(folder, ec)) {
        error = "Cannot open folder: " + folder;
        return false;
    }
    for (auto& entry : fs::recursive_directory_iterator(folder, ec)) {
        if (ec) break;
        if (!entry.is_regular_file(ec)) continue;
        string p = entry.path().string();
        string fname = entry.path().filename().string();
        if (!fname.empty() && fname[0] == '.') continue; // skip hidden files
        if (!isSupportedFile(p)) continue;
        if (entry.file_size(ec) > MAX_BYTES) continue;
        files.push_back(p);
    }

    if (files.empty()) {
        error = "No supported files (.cpp/.h/.c/.txt/.md) found in: " + folder;
        return false;
    }

    sort(files.begin(), files.end()); // normal std::sort

    for (string& f : files) {
        ifstream in(f);
        if (!in.is_open()) continue;
        string content, line;
        while (getline(in, line)) { content += line; content += '\n'; }
        Document doc;
        doc.path = f;
        doc.name = shortName(f);
        tokenize(content, isCodeFile(f), doc.words, doc.lines);
        if (doc.words.empty()) continue;
        doc.buildNormalized();
        docs.push_back(doc);
    }

    if (docs.empty()) { error = "All files in folder are empty."; return false; }
    return true;
}

// ---------- Rolling hash fingerprints ----------
// For each window of k consecutive words, compute one hash.
// Slide the window by one word each time (O(1) per slide).
inline vector<unsigned long long> computeFingerprints(const vector<string>& words, int k) {
    vector<unsigned long long> result;
    if (k <= 0 || (int)words.size() < k) return result;

    const unsigned long long BASE = 131ULL;
    const unsigned long long MOD = 1000000007ULL;

    vector<unsigned long long> tok(words.size());
    for (size_t i = 0; i < words.size(); i++) tok[i] = hashWord(words[i]) % MOD;

    unsigned long long highPow = 1;
    for (int i = 0; i < k - 1; i++) highPow = (highPow * BASE) % MOD;

    unsigned long long winHash = 0;
    for (int i = 0; i < k; i++) winHash = (winHash * BASE + tok[i]) % MOD;

    unordered_set<unsigned long long> uniqueSet;
    uniqueSet.insert(winHash);

    for (size_t i = k; i < words.size(); i++) {
        unsigned long long leaving = (tok[i - k] * highPow) % MOD;
        winHash = (winHash + MOD - leaving) % MOD;
        winHash = (winHash * BASE + tok[i]) % MOD;
        uniqueSet.insert(winHash);
    }

    result.assign(uniqueSet.begin(), uniqueSet.end());
    sort(result.begin(), result.end()); // normal std::sort
    return result;
}

// ---------- Inverted index ----------
// unordered_map: word -> list of (doc, line, count)
// map: word -> doc frequency (keeps words sorted A-Z)
class Index {
private:
    unordered_map<string, vector<Occurrence>> table_;
    map<string, int> vocab_;
    vector<Document> docs_;
    vector<vector<unsigned long long>> fingerprints_;
    int k_ = 5;
    int totalWords_ = 0;

    void addWord(const string& word, int docId, int line) {
        auto& list = table_[word]; // creates empty list if new
        for (auto& occ : list) {
            if (occ.docId == docId) { occ.count++; return; }
        }
        list.push_back(Occurrence{docId, line, 1});
        vocab_[word]++; // count documents containing this word
    }

public:
    void build(const vector<Document>& docs, int k = 5) {
        table_.clear();
        vocab_.clear();
        docs_ = docs;   // own a copy of the documents
        k_ = k;
        totalWords_ = 0;
        fingerprints_.assign(docs.size(), {});

        for (size_t d = 0; d < docs.size(); d++) {
            totalWords_ += (int)docs[d].words.size();
            for (size_t i = 0; i < docs[d].words.size(); i++) {
                addWord(docs[d].words[i], (int)d, docs[d].lines[i]);
            }
            fingerprints_[d] = computeFingerprints(docs[d].words, k_);
        }
    }

    vector<Occurrence> searchWord(const string& word) const {
        auto it = table_.find(word);
        if (it == table_.end()) return {};
        return it->second;
    }

    int docFrequency(const string& word) const {
        auto it = vocab_.find(word);
        return it == vocab_.end() ? 0 : it->second;
    }

    vector<string> sortedVocabulary() const {
        vector<string> out;
        out.reserve(vocab_.size());
        for (auto& kv : vocab_) out.push_back(kv.first); // map is already sorted
        return out;
    }

    const vector<Document>& documents() const { return docs_; }
    const vector<vector<unsigned long long>>& fingerprints() const { return fingerprints_; }

    int docCount() const { return (int)docs_.size(); }
    int totalWords() const { return totalWords_; }
    int uniqueWords() const { return (int)table_.size(); }
    int kgramSize() const { return k_; }
    int bucketCount() const { return (int)table_.bucket_count(); }
    double loadFactor() const { return table_.load_factor(); }

    int totalFingerprints() const {
        int sum = 0;
        for (auto& f : fingerprints_) sum += (int)f.size();
        return sum;
    }
};

// ---------- Similarity (Jaccard) ----------
inline int countShared(const vector<unsigned long long>& a,
                       const vector<unsigned long long>& b) {
    size_t i = 0, j = 0;
    int shared = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) { shared++; i++; j++; }
        else if (a[i] < b[j]) i++;
        else j++;
    }
    return shared;
}

inline double jaccardScore(const vector<unsigned long long>& a,
                           const vector<unsigned long long>& b) {
    int shared = countShared(a, b);
    int total = (int)a.size() + (int)b.size() - shared;
    return total == 0 ? 0.0 : (double)shared / total;
}

// ---------- KMP verification: find exact copied line ranges ----------
inline vector<MatchedSpan> findCopiedSpans(const Document& docA, const Document& docB,
                                           int chunkWords = 6) {
    vector<MatchedSpan> spans;
    if (chunkWords <= 0 || (int)docA.words.size() < chunkWords ||
        (int)docB.words.size() < chunkWords) return spans;

    bool open = false;
    int aStart = 0, aEnd = 0, bStart = 0, bEnd = 0;

    for (int i = 0; i + chunkWords <= (int)docA.words.size(); i++) {
        int last = i + chunkWords - 1;
        int beginChar = docA.wordStart[i];
        int endChar = docA.wordStart[last] + (int)docA.words[last].size();
        string pattern = docA.normalized.substr(beginChar, endChar - beginChar);

        vector<int> raw = kmpSearch(docB.normalized, pattern);
        vector<int> hits;
        for (int pos : raw) {
            int end = pos + (int)pattern.size();
            bool leftOk = (pos == 0 || docB.normalized[pos - 1] == ' ');
            bool rightOk = (end == (int)docB.normalized.size() || docB.normalized[end] == ' ');
            if (leftOk && rightOk) hits.push_back(pos);
        }

        if (hits.empty()) {
            if (open) {
                spans.push_back(MatchedSpan{docA.lines[aStart], docA.lines[aEnd],
                                            docB.lines[bStart], docB.lines[bEnd], aEnd - aStart + 1});
                open = false;
            }
            continue;
        }

        bool continued = false;
        int hitWord = 0;
        for (int h : hits) {
            int cand = docB.wordIndexAt(h);
            if (open && cand == bStart + (i - aStart)) { hitWord = cand; continued = true; break; }
        }
        if (!continued) {
            if (open) {
                spans.push_back(MatchedSpan{docA.lines[aStart], docA.lines[aEnd],
                                            docB.lines[bStart], docB.lines[bEnd], aEnd - aStart + 1});
            }
            hitWord = docB.wordIndexAt(hits[0]);
            open = true;
            aStart = i;
            bStart = hitWord;
        }
        aEnd = last;
        bEnd = hitWord + chunkWords - 1;
    }

    if (open) {
        spans.push_back(MatchedSpan{docA.lines[aStart], docA.lines[aEnd],
                                    docB.lines[bStart], docB.lines[bEnd], aEnd - aStart + 1});
    }
    return spans;
}

// ---------- Compare all pairs ----------
inline vector<PairResult> compareAll(const Index& index, double minScore = 0.08) {
    vector<PairResult> results;
    const auto& fps = index.fingerprints();
    const auto& docs = index.documents();

    for (size_t a = 0; a < fps.size(); a++) {
        for (size_t b = a + 1; b < fps.size(); b++) {
            int shared = countShared(fps[a], fps[b]);
            if (shared == 0) continue;
            double jacc = jaccardScore(fps[a], fps[b]);
            if (jacc < minScore) continue;

            PairResult r;
            r.docA = (int)a;
            r.docB = (int)b;
            r.sharedFingerprints = shared;
            r.jaccard = jacc;
            int smaller = min((int)fps[a].size(), (int)fps[b].size());
            r.containment = (smaller == 0) ? 0.0 : (double)shared / smaller;
            r.spans = findCopiedSpans(docs[a], docs[b], 6);
            r.matchedWords = 0;
            for (auto& s : r.spans) r.matchedWords += s.wordCount;
            results.push_back(r);
        }
    }
    sort(results.begin(), results.end(), [](const PairResult& x, const PairResult& y) {
        return x.jaccard > y.jaccard; // highest first
    });
    return results;
}

// ---------- Graph + BFS clusters (simple adjacency list) ----------
inline vector<vector<int>> findClusters(int numDocs, const vector<PairResult>& pairs,
                                        double threshold) {
    vector<vector<int>> adj(numDocs);
    for (auto& p : pairs) {
        if (p.jaccard >= threshold) {
            adj[p.docA].push_back(p.docB);
            adj[p.docB].push_back(p.docA);
        }
    }
    vector<vector<int>> clusters;
    vector<bool> seen(numDocs, false);
    for (int v = 0; v < numDocs; v++) {
        if (seen[v]) continue;
        // BFS
        vector<int> comp;
        queue<int> q;
        q.push(v);
        seen[v] = true;
        while (!q.empty()) {
            int cur = q.front(); q.pop();
            comp.push_back(cur);
            for (int nb : adj[cur]) {
                if (!seen[nb]) { seen[nb] = true; q.push(nb); }
            }
        }
        if (comp.size() > 1) clusters.push_back(comp);
    }
    return clusters;
}

// ---------- Printing helpers ----------
inline void printLine(ostream& out, char c = '=', int len = 68) {
    for (int i = 0; i < len; i++) out << c;
    out << '\n';
}

inline void printPairsTable(ostream& out, const Index& index,
                            const vector<PairResult>& pairs, bool showSpans) {
    const auto& docs = index.documents();
    printLine(out, '-');
    out << padRight("#", 4) << padRight("DOCUMENT PAIR", 28)
        << padRight("JACCARD", 10) << padRight("CONTAIN", 10)
        << padRight("WORDS", 8) << "VERDICT\n";
    printLine(out, '-');
    for (size_t i = 0; i < pairs.size(); i++) {
        const PairResult& p = pairs[i];
        string label = docs[p.docA].name + " / " + docs[p.docB].name;
        out << padRight(to_string(i + 1), 4)
            << padRight(label, 28)
            << padRight(formatFixed(p.jaccard), 10)
            << padRight(formatFixed(p.containment), 10)
            << padRight(to_string(p.matchedWords), 8)
            << verdictLabel(p.jaccard) << '\n';
        if (showSpans) {
            int shown = 0;
            for (size_t s = 0; s < p.spans.size() && shown < 3; s++, shown++) {
                const MatchedSpan& sp = p.spans[s];
                out << "      KMP match: " << docs[p.docA].name
                    << " lines " << sp.firstStartLine << "-" << sp.firstEndLine
                    << " == " << docs[p.docB].name
                    << " lines " << sp.secondStartLine << "-" << sp.secondEndLine
                    << " (" << sp.wordCount << " words)\n";
            }
            if ((int)p.spans.size() > 3) {
                int rest = 0;
                for (size_t s = 3; s < p.spans.size(); s++) rest += p.spans[s].wordCount;
                out << "      ... (+" << (p.spans.size() - 3) << " more spans, "
                    << rest << " words)\n";
            }
        }
    }
    printLine(out, '-');
}

// ---------- Full evaluation dashboard ----------
inline void runFullEvaluation(const Index& index, const vector<PairResult>& pairs) {
    const auto& docs = index.documents();
    printLine(cout, '=');
    cout << "FULL EVALUATION & ALGORITHM BENCHMARK\n";
    printLine(cout, '=');

    int totalPairs = index.docCount() * (index.docCount() - 1) / 2;
    cout << "\n[1] CORPUS & PLAGIARISM DETECTION (k = " << index.kgramSize() << ")\n";
    cout << "    Documents: " << index.docCount()
         << " | Total words: " << index.totalWords()
         << " | Unique words: " << index.uniqueWords()
         << " | Pairs checked: " << totalPairs
         << " | Flagged: " << pairs.size() << "\n";
    printPairsTable(cout, index, pairs, true);

    cout << "\n[2] SENSITIVITY ANALYSIS (Jaccard score vs window size k)\n";
    printLine(cout, '-');
    cout << padRight("PAIR", 26) << padRight("k=3", 8) << padRight("k=4", 8)
         << padRight("k=5", 8) << padRight("k=6", 8) << "k=7\n";
    printLine(cout, '-');
    for (auto& pr : pairs) {
        int a = pr.docA, b = pr.docB;
        cout << padRight(docs[a].name + " / " + docs[b].name, 26);
        for (int k = 3; k <= 7; k++) {
            auto fa = computeFingerprints(docs[a].words, k);
            auto fb = computeFingerprints(docs[b].words, k);
            cout << padRight(formatFixed(jaccardScore(fa, fb)), 8);
        }
        cout << '\n';
    }
    printLine(cout, '-');

    cout << "\n[3] HASH TABLE (unordered_map) INFO\n";
    cout << "    Buckets: " << index.bucketCount()
         << ", load factor: " << formatFixed(index.loadFactor())
         << ", unique words: " << index.uniqueWords() << "\n";

    cout << "\n[4] VOCABULARY (map, sorted A-Z)\n";
    cout << "    Unique words: " << index.uniqueWords()
         << " (map keeps them sorted automatically)\n";

    string phrase = "int numbers int count";
    cout << "\n[5] STRING MATCHING BENCHMARK (query: \"" << phrase << "\")\n";
    printLine(cout, '-');
    cout << padRight("ALGORITHM", 16) << padRight("MATCHES", 10)
         << padRight("CHAR COMPARISONS", 20) << "TIME (1000 runs)\n";
    printLine(cout, '-');

    const char* names[3] = {"Brute Force", "KMP", "Rabin-Karp"};
    for (int alg = 0; alg < 3; alg++) {
        long long comps = 0;
        int docMatches = 0;
        for (auto& d : docs) {
            vector<int> pos = (alg == 0) ? bruteForceSearch(d.normalized, phrase, &comps)
                              : (alg == 1) ? kmpSearch(d.normalized, phrase, &comps)
                                           : rabinKarpSearch(d.normalized, phrase, &comps);
            if (!pos.empty()) docMatches++;
        }
        clock_t t0 = clock();
        for (int rep = 0; rep < 1000; rep++) {
            for (auto& d : docs) {
                if (alg == 0) bruteForceSearch(d.normalized, phrase);
                else if (alg == 1) kmpSearch(d.normalized, phrase);
                else rabinKarpSearch(d.normalized, phrase);
            }
        }
        double ms = elapsedMs(t0);
        cout << padRight(names[alg], 16)
             << padRight(to_string(docMatches), 10)
             << padRight(to_string(comps), 20)
             << formatFixed(ms, 2) << " ms\n";
    }
    printLine(cout, '-');

    auto clusters = findClusters(index.docCount(), pairs, 0.35);
    cout << "\n[6] SIMILARITY GRAPH CLUSTERS (BFS, threshold >= 0.35)\n";
    cout << "    Documents: " << index.docCount()
         << " | Clusters: " << clusters.size() << "\n";
    for (size_t c = 0; c < clusters.size(); c++) {
        cout << "    Cluster " << (c + 1) << ": ";
        for (size_t j = 0; j < clusters[c].size(); j++) {
            if (j > 0) cout << ", ";
            cout << docs[clusters[c][j]].name;
        }
        cout << '\n';
    }
    printLine(cout, '=');
}

#endif
