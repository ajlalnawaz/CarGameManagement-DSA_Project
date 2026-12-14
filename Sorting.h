#pragma once
// ============================================================================
//  Sorting.h  -  arrays, sorting algorithms and searching algorithms
//  Every sort fills a SortStats so the Leaderboard / Analysis screens can show
//  the real number of comparisons and moves (time-complexity analysis).
// ============================================================================
#include <string>
#include <chrono>
using namespace std;

struct ScoreEntry {
    string name;
    double time;
    string difficulty;

    ScoreEntry() : name(""), time(0), difficulty("") {}
    ScoreEntry(const string& n, double t, const string& d) : name(n), time(t), difficulty(d) {}
    bool operator<(const ScoreEntry& other) const { return time < other.time; }
};

struct SortStats {
    long long comparisons;
    long long moves;
    double micros;
    SortStats() : comparisons(0), moves(0), micros(0) {}
};

// small stopwatch used by all wrappers
struct Stopwatch {
    chrono::high_resolution_clock::time_point t0;
    Stopwatch() { t0 = chrono::high_resolution_clock::now(); }
    double micros() const {
        return chrono::duration<double, micro>(chrono::high_resolution_clock::now() - t0).count();
    }
};

// ----------------------------------------------------------------------------
//  BUBBLE SORT      best O(n)   average O(n^2)   worst O(n^2)   space O(1)
//  (stops early when a full pass makes no swap)
// ----------------------------------------------------------------------------
template <typename T>
void bubbleSort(T* a, int n, SortStats& s) {
    Stopwatch sw;
    for (int i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - i; ++j) {
            s.comparisons++;
            if (a[j + 1] < a[j]) {
                T tmp = a[j]; a[j] = a[j + 1]; a[j + 1] = tmp;
                s.moves += 3;
                swapped = true;
            }
        }
        if (!swapped) break;
    }
    s.micros = sw.micros();
}

// ----------------------------------------------------------------------------
//  INSERTION SORT   best O(n)   average O(n^2)   worst O(n^2)   space O(1)
// ----------------------------------------------------------------------------
template <typename T>
void insertionSort(T* a, int n, SortStats& s) {
    Stopwatch sw;
    for (int i = 1; i < n; ++i) {
        T key = a[i];
        int j = i - 1;
        while (j >= 0) {
            s.comparisons++;
            if (key < a[j]) { a[j + 1] = a[j]; s.moves++; j--; }
            else break;
        }
        a[j + 1] = key;
        s.moves++;
    }
    s.micros = sw.micros();
}

// ----------------------------------------------------------------------------
//  MERGE SORT (recursive)   best/average/worst O(n log n)   space O(n)
// ----------------------------------------------------------------------------
template <typename T>
void mergeSortRec(T* a, T* tmp, int lo, int hi, SortStats& s) {   // sorts a[lo..hi)
    if (hi - lo < 2) return;                    // base case: 0 or 1 element
    int mid = lo + (hi - lo) / 2;
    mergeSortRec(a, tmp, lo, mid, s);           // sort left half
    mergeSortRec(a, tmp, mid, hi, s);           // sort right half

    int i = lo, j = mid, k = lo;                // merge the two sorted halves
    while (i < mid && j < hi) {
        s.comparisons++;
        if (a[j] < a[i]) tmp[k++] = a[j++];
        else             tmp[k++] = a[i++];
        s.moves++;
    }
    while (i < mid) { tmp[k++] = a[i++]; s.moves++; }
    while (j < hi) { tmp[k++] = a[j++]; s.moves++; }
    for (int x = lo; x < hi; ++x) a[x] = tmp[x];
}

template <typename T>
void mergeSort(T* a, int n, SortStats& s) {
    Stopwatch sw;
    if (n > 1) {
        T* tmp = new T[n];
        mergeSortRec(a, tmp, 0, n, s);
        delete[] tmp;
    }
    s.micros = sw.micros();
}

// ----------------------------------------------------------------------------
//  SEARCHING
// ----------------------------------------------------------------------------

// Linear search by name (case-insensitive). O(n). Returns index or -1.
inline string lowerCase(string s) {
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = (char)(s[i] - 'A' + 'a');
    return s;
}

inline int linearSearchByName(const ScoreEntry* a, int n, const string& name, long long& comparisons) {
    string target = lowerCase(name);
    for (int i = 0; i < n; ++i) {
        comparisons++;
        if (lowerCase(a[i].name) == target) return i;
    }
    return -1;
}

// Recursive binary search on an array sorted by time.  O(log n)
// Returns the first index whose time is >= t  (= how many scores are faster).
inline int lowerBoundRec(const ScoreEntry* a, int lo, int hi, double t, long long& comparisons) {
    if (lo >= hi) return lo;                         // base case: empty range
    int mid = lo + (hi - lo) / 2;
    comparisons++;
    if (a[mid].time < t) return lowerBoundRec(a, mid + 1, hi, t, comparisons);   // go right
    return lowerBoundRec(a, lo, mid, t, comparisons);                             // go left
}

// Plain integer binary search (used by the analysis screen).  O(log n)
inline int binarySearchInt(const int* a, int n, int target, long long& comparisons) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        comparisons++;
        if (a[mid] == target) return mid;
        if (a[mid] < target) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}
