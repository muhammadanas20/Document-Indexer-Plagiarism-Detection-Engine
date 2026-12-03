// Document Indexer & Plagiarism Detection Engine
// Simple, plain C++17 implementation using only normal std tools.
//
// Build:  g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o plag-detect
// Run:    ./plag-detect samples/students
//         ./plag-detect samples/students --eval

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <queue>
#include <cctype>
using namespace std;

#include "engine.h"

Index indexer;
vector<PairResult> detected;
bool loaded = false;
string folderPath;

void printMenu() {
    printLine(cout, '=');
    cout << "DOCUMENT INDEXER & PLAGIARISM DETECTION ENGINE\n";
    printLine(cout, '=');
    cout << "1  Load folder & build index\n";
    cout << "2  Show corpus statistics\n";
    cout << "3  Search a word (hash table)\n";
    cout << "4  Search a phrase (KMP)\n";
    cout << "5  Detect plagiarism (all pairs)\n";
    cout << "6  Show Top-K matches (priority_queue)\n";
    cout << "7  Show leaderboard (sorted by score)\n";
    cout << "8  Show copied clusters (BFS)\n";
    cout << "9  Show vocabulary / binary search\n";
    cout << "10 Full evaluation report\n";
    cout << "0  Exit\n";
    printLine(cout, '=');
}

void doLoad(const string& folder) {
    vector<Document> docs;
    string error;
    clock_t t0 = clock();
    if (!loadFolder(folder, docs, error)) {
        cout << "Error: " << error << "\n";
        return;
    }
    double ms = elapsedMs(t0);
    indexer.build(docs, 5);
    loaded = true;
    folderPath = folder;
    detected.clear();
    cout << "Loaded " << docs.size() << " file(s), " << indexer.totalWords()
         << " words, " << indexer.uniqueWords() << " distinct words ("
         << formatFixed(ms, 2) << " ms)\n";
}

void doDetect() {
    if (!loaded) { cout << "Please load a folder first (option 1).\n"; return; }
    clock_t t0 = clock();
    detected = compareAll(indexer, 0.08);
    double ms = elapsedMs(t0);
    cout << "Checked " << indexer.docCount() * (indexer.docCount() - 1) / 2
         << " pairs in " << formatFixed(ms, 2) << " ms. Flagged: " << detected.size() << "\n";
    printPairsTable(cout, indexer, detected, true);
}

void doTopK() {
    if (!loaded) { cout << "Please load a folder first (option 1).\n"; return; }
    if (detected.empty()) detected = compareAll(indexer, 0.08);

    int k = 3;
    cout << "How many top matches? (default 3): ";
    string line;
    getline(cin, line);
    if (!line.empty()) {
        try { k = stoi(line); } catch (...) { k = 3; }
    }
    if (k < 1) k = 1;

    // priority_queue = max-heap by score (see ScoreItem::operator<)
    priority_queue<ScoreItem> heap;
    for (auto& p : detected) {
        heap.push(ScoreItem{p.jaccard, p.docA, p.docB});
    }

    const auto& docs = indexer.documents();
    cout << "\nTop " << k << " most similar pairs:\n";
    printLine(cout, '-');
    for (int i = 0; i < k && !heap.empty(); i++) {
        ScoreItem top = heap.top();
        heap.pop();
        cout << (i + 1) << ". " << docs[top.docA].name << " / " << docs[top.docB].name
             << "  score = " << formatFixed(top.score)
             << "  [" << verdictLabel(top.score) << "]\n";
    }
    printLine(cout, '-');
}

void doWordSearch() {
    if (!loaded) { cout << "Please load a folder first (option 1).\n"; return; }
    cout << "Enter a word: ";
    string word;
    getline(cin, word);
    for (auto& c : word) c = (char)tolower((unsigned char)c);

    auto hits = indexer.searchWord(word);
    if (hits.empty()) { cout << "'" << word << "' not found in the corpus.\n"; return; }

    const auto& docs = indexer.documents();
    cout << "\n'" << word << "' appears in " << hits.size() << " file(s):\n";
    printLine(cout, '-');
    for (auto& occ : hits) {
        cout << "  " << padRight(docs[occ.docId].name, 16)
             << "count = " << padRight(to_string(occ.count), 6)
             << "first line = " << occ.firstLine << "\n";
    }
    printLine(cout, '-');
}

void doPhraseSearch() {
    if (!loaded) { cout << "Please load a folder first (option 1).\n"; return; }
    cout << "Enter a phrase: ";
    string phrase;
    getline(cin, phrase);

    // Normalize the phrase the same way documents are normalized.
    vector<string> words;
    vector<int> lines;
    tokenize(phrase, false, words, lines);
    if (words.empty()) { cout << "Empty phrase.\n"; return; }

    string pattern;
    for (size_t i = 0; i < words.size(); i++) {
        if (i > 0) pattern += ' ';
        pattern += words[i];
    }

    const auto& docs = indexer.documents();
    int found = 0;
    cout << "\nSearching for: \"" << pattern << "\"\n";
    printLine(cout, '-');
    for (auto& d : docs) {
        vector<int> positions = kmpSearch(d.normalized, pattern);
        if (positions.empty()) continue;
        found++;
        cout << "  " << padRight(d.name, 16) << positions.size() << " match(es), first at line "
             << d.lineAt(positions[0]) << "\n";
    }
    printLine(cout, '-');
    cout << "Found in " << found << " file(s).\n";
}

void doLeaderboard() {
    if (!loaded) { cout << "Please load a folder first (option 1).\n"; return; }
    if (detected.empty()) detected = compareAll(indexer, 0.08);

    // std::sort = Merge Sort, O(n log n)
    vector<PairResult> sorted = detected;
    sort(sorted.begin(), sorted.end(), [](const PairResult& x, const PairResult& y) {
        if (x.jaccard != y.jaccard) return x.jaccard > y.jaccard;
        return x.containment > y.containment;
    });

    const auto& docs = indexer.documents();
    cout << "\nLEADERBOARD (sorted by Jaccard score)\n";
    printLine(cout, '-');
    for (size_t i = 0; i < sorted.size(); i++) {
        cout << padRight(to_string(i + 1) + ".", 5)
             << padRight(docs[sorted[i].docA].name + " / " + docs[sorted[i].docB].name, 30)
             << padRight(formatFixed(sorted[i].jaccard), 10)
             << verdictLabel(sorted[i].jaccard) << "\n";
    }
    printLine(cout, '-');
}

void doClusters() {
    if (!loaded) { cout << "Please load a folder first (option 1).\n"; return; }
    if (detected.empty()) detected = compareAll(indexer, 0.08);

    const auto& docs = indexer.documents();
    auto clusters = findClusters(indexer.docCount(), detected, 0.35);

    cout << "\nCOPIED CLUSTERS (BFS, score >= 0.35)\n";
    printLine(cout, '-');
    if (clusters.empty()) {
        cout << "  No copy clusters found.\n";
    } else {
        for (size_t c = 0; c < clusters.size(); c++) {
            cout << "  Cluster " << (c + 1) << ": ";
            for (size_t j = 0; j < clusters[c].size(); j++) {
                if (j > 0) cout << ", ";
                cout << docs[clusters[c][j]].name;
            }
            cout << "\n";
        }
    }
    printLine(cout, '-');
}

void doVocabulary() {
    if (!loaded) { cout << "Please load a folder first (option 1).\n"; return; }
    vector<string> vocab = indexer.sortedVocabulary();
    cout << "\nVOCABULARY (" << vocab.size() << " unique words, sorted A-Z)\n";
    printLine(cout, '-');
    for (size_t i = 0; i < vocab.size(); i++) {
        cout << padRight(vocab[i], 20) << "docs = " << indexer.docFrequency(vocab[i]) << "\n";
    }
    printLine(cout, '-');

    cout << "Binary search for a word (press Enter to skip): ";
    string word;
    getline(cin, word);
    if (word.empty()) return;
    for (auto& c : word) c = (char)tolower((unsigned char)c);
    int pos = binarySearchWord(vocab, word);
    if (pos >= 0) cout << "'" << word << "' found at position " << pos << ".\n";
    else cout << "'" << word << "' is not in the vocabulary.\n";
}

int main(int argc, char* argv[]) {
    // Command line: ./plag-detect <folder> [--eval]
    bool evalMode = false;
    if (argc > 1) {
        string first = argv[1];
        if (first == "--help" || first == "-h") {
            cout << "Usage: " << argv[0] << " <folder> [--eval]\n";
            return 0;
        }
        folderPath = first;
    }
    if (argc > 2) {
        string flag = argv[2];
        if (flag == "--eval") evalMode = true;
    }

    if (!folderPath.empty()) doLoad(folderPath);

    if (evalMode) {
        if (!loaded) return 1;
        detected = compareAll(indexer, 0.08);
        runFullEvaluation(indexer, detected);
        return 0;
    }

    while (true) {
        cout << "\n";
        printMenu();
        if (loaded) cout << "Loaded: " << folderPath << " (" << indexer.docCount() << " files)\n";
        cout << "Choice: ";

        string choice;
        if (!getline(cin, choice)) break; // end of input
        if (choice == "0" || choice == "exit" || choice == "q") break;

        if (choice == "1") {
            cout << "Folder path" << (folderPath.empty() ? "" : " [" + folderPath + "]") << ": ";
            string path;
            getline(cin, path);
            if (path.empty()) path = folderPath;
            if (!path.empty()) doLoad(path);
        } else if (choice == "2") {
            if (!loaded) { cout << "Please load a folder first (option 1).\n"; continue; }
            cout << "\nCORPUS STATISTICS\n";
            printLine(cout, '-');
            cout << "  Folder          : " << folderPath << "\n";
            cout << "  Documents       : " << indexer.docCount() << "\n";
            cout << "  Total words     : " << indexer.totalWords() << "\n";
            cout << "  Unique words    : " << indexer.uniqueWords() << "\n";
            cout << "  Fingerprints    : " << indexer.totalFingerprints()
                 << " (window k = " << indexer.kgramSize() << ")\n";
            cout << "  Hash buckets    : " << indexer.bucketCount()
                 << " (load " << formatFixed(indexer.loadFactor()) << ")\n";
            cout << "  Possible pairs  : " << indexer.docCount() * (indexer.docCount() - 1) / 2 << "\n";
            printLine(cout, '-');
            for (auto& d : indexer.documents()) {
                cout << "  " << padRight(d.name, 16) << d.words.size() << " words\n";
            }
        } else if (choice == "3") {
            doWordSearch();
        } else if (choice == "4") {
            doPhraseSearch();
        } else if (choice == "5") {
            doDetect();
        } else if (choice == "6") {
            doTopK();
        } else if (choice == "7") {
            doLeaderboard();
        } else if (choice == "8") {
            doClusters();
        } else if (choice == "9") {
            doVocabulary();
        } else if (choice == "10") {
            if (!loaded) { cout << "Please load a folder first (option 1).\n"; continue; }
            detected = compareAll(indexer, 0.08);
            runFullEvaluation(indexer, detected);
        } else {
            cout << "Unknown choice: " << choice << "\n";
        }
    }

    cout << "Goodbye!\n";
    return 0;
}
