#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <string>
#include <vector>
#include <algorithm>
using namespace std;

// All algorithms are simple and use normal std tools.
// Sorting is done with std::sort, binary search with std::lower_bound.

// ---------- String matching: Brute Force ----------
vector<int> bruteForceSearch(const string& text, const string& pattern,
                             long long* comparisons = nullptr) {
    vector<int> positions;
    int n = (int)text.size(), m = (int)pattern.size();
    if (m == 0 || m > n) return positions;
    for (int i = 0; i <= n - m; i++) {
        int j = 0;
        while (j < m) {
            if (comparisons) (*comparisons)++;
            if (text[i + j] != pattern[j]) break;
            j++;
        }
        if (j == m) positions.push_back(i);
    }
    return positions;
}

// ---------- String matching: KMP ----------
// Build LPS (longest prefix which is also suffix) table
vector<int> buildLPS(const string& pattern) {
    int m = (int)pattern.size();
    vector<int> lps(m, 0);
    int len = 0;
    for (int i = 1; i < m; i++) {
        while (len > 0 && pattern[i] != pattern[len]) len = lps[len - 1];
        if (pattern[i] == pattern[len]) len++;
        lps[i] = len;
    }
    return lps;
}

vector<int> kmpSearch(const string& text, const string& pattern,
                      long long* comparisons = nullptr) {
    vector<int> positions;
    int n = (int)text.size(), m = (int)pattern.size();
    if (m == 0 || m > n) return positions;
    vector<int> lps = buildLPS(pattern);
    int j = 0;
    for (int i = 0; i < n; i++) {
        while (j > 0 && text[i] != pattern[j]) {
            if (comparisons) (*comparisons)++;
            j = lps[j - 1];
        }
        if (comparisons) (*comparisons)++;
        if (text[i] == pattern[j]) j++;
        if (j == m) {
            positions.push_back(i - m + 1);
            j = lps[j - 1];
        }
    }
    return positions;
}

// ---------- String matching: Rabin-Karp (rolling hash) ----------
vector<int> rabinKarpSearch(const string& text, const string& pattern,
                            long long* comparisons = nullptr) {
    vector<int> positions;
    int n = (int)text.size(), m = (int)pattern.size();
    if (m == 0 || m > n) return positions;

    const unsigned long long BASE = 257ULL;
    const unsigned long long MOD = 1000000007ULL;

    unsigned long long highPow = 1;
    for (int i = 0; i < m - 1; i++) highPow = (highPow * BASE) % MOD;

    unsigned long long patHash = 0, winHash = 0;
    for (int i = 0; i < m; i++) {
        patHash = (patHash * BASE + (unsigned char)pattern[i]) % MOD;
        winHash = (winHash * BASE + (unsigned char)text[i]) % MOD;
    }

    for (int i = 0; i <= n - m; i++) {
        if (winHash == patHash) {
            bool match = true;
            for (int j = 0; j < m; j++) {
                if (comparisons) (*comparisons)++;
                if (text[i + j] != pattern[j]) { match = false; break; }
            }
            if (match) positions.push_back(i);
        }
        if (i < n - m) {
            unsigned long long leaving = ((unsigned char)text[i] * highPow) % MOD;
            winHash = (winHash + MOD - leaving) % MOD;
            winHash = (winHash * BASE + (unsigned char)text[i + m]) % MOD;
        }
    }
    return positions;
}

// ---------- Binary search on sorted words ----------
int binarySearchWord(const vector<string>& sortedWords, const string& target) {
    auto it = lower_bound(sortedWords.begin(), sortedWords.end(), target);
    if (it != sortedWords.end() && *it == target) return (int)(it - sortedWords.begin());
    return -1;
}

#endif
