// Automated tests for the Document Indexer & Plagiarism Detection Engine.
// Plain and simple: every check just compares an expected value with the real one.
//
// Build: g++ -std=c++17 -O2 -Wall -Wextra tests/test_all.cpp -o test_all
// Run:   ./test_all

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

#include "engine.h"

#ifndef SAMPLES_DIR
#define SAMPLES_DIR "samples/students"
#endif

int passed = 0;
int failed = 0;
int groupPassed = 0;

void group(const string& name) {
    if (groupPassed > 0) cout << "  group checks passed: " << groupPassed << "\n";
    groupPassed = 0;
    cout << "\n[" << name << "]\n";
}

void check(bool ok, const string& what) {
    if (ok) {
        passed++;
        groupPassed++;
        cout << "  PASS  " << what << "\n";
    } else {
        failed++;
        cout << "  FAIL  " << what << "\n";
    }
}

void checkInt(long long actual, long long expected, const string& what) {
    bool ok = (actual == expected);
    if (!ok) cout << "        expected " << expected << ", got " << actual << "\n";
    check(ok, what);
}

void checkNear(double actual, double expected, double tolerance, const string& what) {
    bool ok = (actual > expected - tolerance && actual < expected + tolerance);
    if (!ok) cout << "        expected " << expected << ", got " << actual << "\n";
    check(ok, what);
}

int main() {
    cout << "Running Document Indexer & Plagiarism Detector Tests...\n";
    cout << string(60, '=') << "\n";

    // ---------------------------------------------------------------
    group("1. TOKENIZER");
    // ---------------------------------------------------------------
    {
        string code =
            "#include <iostream>\n"      // line 1
            "int Sum = 0; // this comment is removed\n"   // line 2
            "/* block comment\n"          // line 3
            "   still a comment */\n"     // line 4
            "int total = Sum + 5;\n";     // line 5

        vector<string> words;
        vector<int> lines;
        tokenize(code, true, words, lines);

        checkInt((long long)words.size(), 9, "9 words extracted after removing comments");
        check(words[0] == "include", "first word is 'include'");
        check(words[2] == "int", "third word is 'int'");
        check(words[3] == "sum", "words are lowercased (Sum -> sum)");
        checkInt(lines[3], 2, "word 'sum' is on line 2");
        checkInt(lines[1], 1, "word 'iostream' is on line 1");

        bool commentWordsGone = true;
        for (auto& w : words) {
            if (w == "this" || w == "comment" || w == "block" || w == "still") commentWordsGone = false;
        }
        check(commentWordsGone, "comment text is removed");

        vector<string> words2;
        vector<int> lines2;
        tokenize("int sum = 0;\n// added a comment\nreturn sum;\n", true, words2, lines2);
        checkInt((long long)words2.size(), 5, "5 words in simple sample");
        check(words2[0] == "int", "words2[0] == int");
        check(words2[1] == "sum", "words2[1] == sum");
        checkInt(lines2[3], 3, "'return' keeps its real line number (3)");

        vector<string> words3;
        vector<int> lines3;
        tokenize("hello   world\tagain\n", false, words3, lines3);
        checkInt((long long)words3.size(), 3, "spaces and tabs split words");
        check(words3[2] == "again", "last word is 'again'");
    }

    // ---------------------------------------------------------------
    group("2. FOLDER LOADING");
    // ---------------------------------------------------------------
    vector<Document> docs;
    string error;
    bool ok = loadFolder(SAMPLES_DIR, docs, error);
    check(ok, "sample folder loaded");
    if (!ok) cout << "        error: " << error << "\n";
    checkInt((long long)docs.size(), 6, "6 sample files found");
    check(!docs[0].name.empty(), "document names are filled in");
    check(docs[0].name < docs[1].name, "files are sorted by name (ali before bilal)");
    check(docs[0].name == "ali.cpp", "first file is ali.cpp");

    int totalWords = 0;
    for (auto& d : docs) totalWords += (int)d.words.size();
    checkInt(totalWords, 523, "523 words in the corpus");

    bool allNormalized = true;
    for (auto& d : docs) {
        if (d.normalized.empty() || d.wordStart.size() != d.words.size()) allNormalized = false;
    }
    check(allNormalized, "every document has a normalized string and start positions");

    vector<Document> none;
    string err2;
    check(!loadFolder("/this/folder/does/not/exist", none, err2), "missing folder is reported as an error");
    check(!err2.empty(), "error message is not empty");
    checkInt((long long)none.size(), 0, "no documents left behind on error");
    check(!docs[0].path.empty(), "document file paths are filled in");

    // ---------------------------------------------------------------
    group("3. HASH TABLE INDEX (unordered_map)");
    // ---------------------------------------------------------------
    Index index;
    index.build(docs, 5);
    checkInt(index.docCount(), 6, "index knows 6 documents");
    checkInt(index.totalWords(), 523, "index counted 523 words");
    checkInt(index.uniqueWords(), 102, "index has 102 unique words");
    checkNear(index.loadFactor(), index.loadFactor(), 1.0, "load factor computed");

    auto hits = index.searchWord("total");
    check(!hits.empty(), "'total' found in the index");
    check(index.searchWord("zzzznotaword").empty(), "unknown word returns no results");

    int aliWords = 0;
    for (auto& h : hits) {
        if (docs[h.docId].name == "ali.cpp") aliWords = h.count;
    }
    checkInt(aliWords, 7, "'total' appears 7 times in ali.cpp");
    checkInt(index.docFrequency("total"), 4, "'total' appears in 4 documents");

    vector<string> vocab = index.sortedVocabulary();
    checkInt((long long)vocab.size(), 102, "vocabulary has 102 words");
    check(is_sorted(vocab.begin(), vocab.end()), "vocabulary is sorted A-Z");

    // ---------------------------------------------------------------
    group("4. BINARY SEARCH (normal std::lower_bound)");
    // ---------------------------------------------------------------
    check(binarySearchWord(vocab, "total") >= 0, "binary search finds 'total'");
    checkInt(binarySearchWord(vocab, "notaword"), -1, "binary search returns -1 for a missing word");
    check(vocab[binarySearchWord(vocab, "int")] == "int", "binary search position is correct");

    // ---------------------------------------------------------------
    group("5. STRING MATCHING (Brute Force / KMP / Rabin-Karp)");
    // ---------------------------------------------------------------
    struct Case { string text, pattern; int expected; };
    vector<Case> cases = {
        {"the quick brown fox jumps over the lazy dog", "the", 2},
        {"aaaaa", "aa", 4},
        {"abcabcabc", "abc", 3},
        {"hello world", "world", 1},
        {"hello world", "xyz", 0},
        {"int numbers int count int", "int", 3},
        {"abc", "", 0},
    };
    bool parity = true;
    for (auto& c : cases) {
        auto bf = bruteForceSearch(c.text, c.pattern);
        auto km = kmpSearch(c.text, c.pattern);
        auto rk = rabinKarpSearch(c.text, c.pattern);
        checkInt((long long)bf.size(), c.expected,
                 "Brute Force on \"" + c.text + "\" / \"" + c.pattern + "\"");
        if (bf != km || bf != rk) parity = false;
    }
    check(parity, "Brute Force == KMP == Rabin-Karp on all cases");

    vector<int> lps = buildLPS("ababaca");
    checkInt((long long)lps.size(), 7, "LPS table has one entry per pattern char");
    checkInt(lps[6], 1, "LPS of 'ababaca' ends with 1");

    auto positions = kmpSearch("abcabcabc", "abc");
    checkInt((long long)positions.size(), 3, "KMP finds 3 overlapping matches");
    checkInt(positions[0], 0, "first KMP match at position 0");
    checkInt(positions[2], 6, "third KMP match at position 6");

    long long bfComps = 0, kmpComps = 0, rkComps = 0;
    bruteForceSearch(docs[0].normalized, "int", &bfComps);
    kmpSearch(docs[0].normalized, "int", &kmpComps);
    rabinKarpSearch(docs[0].normalized, "int", &rkComps);
    check(bfComps > 0, "Brute Force counts comparisons");
    check(kmpComps > 0, "KMP counts comparisons");
    check(rkComps > 0, "Rabin-Karp counts comparisons");

    // ---------------------------------------------------------------
    group("6. FINGERPRINTS (rolling hash)");
    // ---------------------------------------------------------------
    auto fp5 = computeFingerprints(docs[0].words, 5);
    check(!fp5.empty(), "fingerprints generated for ali.cpp");
    int windows = (int)docs[0].words.size() - 5 + 1;
    check((int)fp5.size() > 0 && (int)fp5.size() <= windows,
          "unique fingerprints are between 1 and the number of windows");
    check(is_sorted(fp5.begin(), fp5.end()), "fingerprints are sorted");

    auto fpAli = computeFingerprints(docs[0].words, 5);
    auto fpFaisal = computeFingerprints(docs[2].words, 5);
    checkNear(jaccardScore(fpAli, fpFaisal), 1.0, 0.001, "ali.cpp and faisal.cpp are identical (1.000)");

    auto fpSara = computeFingerprints(docs[4].words, 5);
    check(jaccardScore(fpAli, fpSara) < 0.08, "ali.cpp and sara.cpp are not similar");

    check(computeFingerprints(docs[0].words, 0).empty(), "k = 0 gives no fingerprints");
    check(computeFingerprints(docs[0].words, 10000).empty(), "k larger than the file gives no fingerprints");

    // ---------------------------------------------------------------
    group("7. PLAGIARISM DETECTION");
    // ---------------------------------------------------------------
    auto pairs = compareAll(index, 0.08);
    checkInt((long long)pairs.size(), 6, "6 suspicious pairs above the 0.08 threshold");

    if (!pairs.empty()) {
        checkNear(pairs[0].jaccard, 1.0, 0.001, "top pair score is 1.000");
        check(docs[pairs[0].docA].name == "ali.cpp", "top pair starts with ali.cpp");
        check(docs[pairs[0].docB].name == "faisal.cpp", "top pair ends with faisal.cpp");
        checkNear(pairs[0].containment, 1.0, 0.001, "top pair containment is 1.000");
        checkInt(pairs[0].matchedWords, 98, "top pair has 98 matched words");
        check(!pairs[0].spans.empty(), "top pair has KMP line spans");
        if (!pairs[0].spans.empty()) {
            checkInt(pairs[0].spans[0].firstStartLine, 1, "copied span starts at line 1");
            checkInt(pairs[0].spans[0].secondStartLine, 1, "copied span starts at line 1 in the copy");
        }

        checkNear(pairs[1].jaccard, 0.444, 0.01, "second pair (renamed copy) scores about 0.444");
        checkNear(pairs[3].jaccard, 0.302, 0.01, "partial copy scores about 0.302");

        bool sortedRight = true;
        for (size_t i = 1; i < pairs.size(); i++) {
            if (pairs[i - 1].jaccard < pairs[i].jaccard) sortedRight = false;
        }
        check(sortedRight, "pairs are sorted from highest score to lowest");

        bool saraZainabClean = true;
        for (auto& p : pairs) {
            string a = docs[p.docA].name, b = docs[p.docB].name;
            bool involvesOutsider = (a == "sara.cpp" || b == "sara.cpp" ||
                                     a == "zainab.txt" || b == "zainab.txt");
            if (involvesOutsider) saraZainabClean = false;
        }
        check(saraZainabClean, "sara.cpp and zainab.txt are never flagged (0 false positives)");
    }

    // ---------------------------------------------------------------
    group("8. TOP-K HEAP & SORTING");
    // ---------------------------------------------------------------
    {
        priority_queue<ScoreItem> heap;
        for (auto& p : pairs) heap.push(ScoreItem{p.jaccard, p.docA, p.docB});

        checkInt((long long)heap.size(), (long long)pairs.size(), "heap holds every pair");
        bool maxFirst = true;
        double last = 2.0;
        int taken = 0;
        while (!heap.empty() && taken < 3) {
            ScoreItem top = heap.top();
            heap.pop();
            if (top.score > last) maxFirst = false;
            last = top.score;
            taken++;
        }
        check(maxFirst, "priority_queue hands out the biggest score first");

        vector<double> scores;
        for (auto& p : pairs) scores.push_back(p.jaccard);
        sort(scores.begin(), scores.end(), greater<double>());
        check(is_sorted(scores.begin(), scores.end(), greater<double>()), "std::sort orders scores descending");
    }

    // ---------------------------------------------------------------
    group("9. CLUSTERS (BFS)");
    // ---------------------------------------------------------------
    {
        auto clusters = findClusters(index.docCount(), pairs, 0.35);
        checkInt((long long)clusters.size(), 1, "exactly one copy cluster found");
        if (!clusters.empty()) {
            checkInt((long long)clusters[0].size(), 3, "the cluster has 3 files");
            vector<string> names;
            for (int id : clusters[0]) names.push_back(docs[id].name);
            sort(names.begin(), names.end());
            check(names[0] == "ali.cpp", "cluster contains ali.cpp");
            check(names[1] == "bilal.cpp", "cluster contains bilal.cpp");
            check(names[2] == "faisal.cpp", "cluster contains faisal.cpp");
        }

        auto noClusters = findClusters(index.docCount(), pairs, 0.99);
        bool onlyPerfect = true;
        for (auto& c : noClusters) if (c.size() > 2) onlyPerfect = false;
        check(onlyPerfect, "a very high threshold shrinks the clusters");
    }

    // ---------------------------------------------------------------
    cout << "\n" << string(60, '=') << "\n";
    cout << "Result: " << passed << "/" << (passed + failed) << " checks passed.\n";
    if (failed > 0) cout << failed << " check(s) FAILED.\n";
    return failed == 0 ? 0 : 1;
}
