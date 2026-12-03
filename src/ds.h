#ifndef DS_H
#define DS_H

#include <string>
#include <vector>
using namespace std;

// Simple structs to hold document data.
// We use normal std::vector and std::string everywhere - no custom classes.

struct Document {
    string path;
    string name;
    vector<string> words;      // tokenized words (lowercase)
    vector<int> lines;         // line number for each word
    string normalized;         // words joined by single space
    vector<int> wordStart;     // char position of each word in normalized

    void buildNormalized() {
        normalized.clear();
        wordStart.clear();
        for (size_t i = 0; i < words.size(); i++) {
            if (i > 0) normalized.push_back(' ');
            wordStart.push_back((int)normalized.size());
            normalized += words[i];
        }
    }

    // Which word index contains this char position? (binary search)
    int wordIndexAt(int charPos) const {
        if (words.empty()) return 0;
        int lo = 0, hi = (int)wordStart.size() - 1;
        while (lo < hi) {
            int mid = lo + (hi - lo + 1) / 2;
            if (wordStart[mid] <= charPos) lo = mid;
            else hi = mid - 1;
        }
        return lo;
    }

    int lineAt(int charPos) const {
        if (words.empty()) return 0;
        return lines[wordIndexAt(charPos)];
    }
};

struct Occurrence {
    int docId;
    int firstLine;
    int count;
};

struct MatchedSpan {
    int firstStartLine, firstEndLine;
    int secondStartLine, secondEndLine;
    int wordCount;
};

struct PairResult {
    int docA, docB;
    double jaccard;
    double containment;
    int sharedFingerprints;
    int matchedWords;
    vector<MatchedSpan> spans;
};

struct ScoreItem {
    double score;
    int docA;
    int docB;
    bool operator<(ScoreItem const& other) const {
        return score < other.score; // for priority_queue (max-heap)
    }
};

// Simple hash for words (used for rolling hash fingerprints)
inline unsigned long long hashWord(const string& s) {
    unsigned long long h = 5381;
    for (char c : s) h = h * 31ULL + (unsigned char)c;
    return h;
}

#endif
