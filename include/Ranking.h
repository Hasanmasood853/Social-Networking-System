#pragma once
#include "MyContainers.h"
#include <chrono>
#include <iostream>
#include <iomanip>

struct RankEntry {
    int userID = -1;
    double score = 0;
    RankEntry() = default;
    RankEntry(int id, double value) : userID(id), score(value) {}
};

namespace Ranking {
// Both sorts use descending scores, then ascending IDs for ties.
inline bool before(const RankEntry& a, const RankEntry& b) {
    return a.score > b.score || (a.score == b.score && a.userID < b.userID);
}

inline MyVector<RankEntry> insertion(const MyVector<RankEntry>& input) {
    MyVector<RankEntry> result(input);
    for (int i = 1; i < result.size(); ++i) {
        RankEntry key = result[i];
        int j = i - 1;
        while (j >= 0 && before(key, result[j])) {
            result[j+1] = result[j];
            --j;
        }
        result[j+1] = key;
    }
    return result;
}

inline MyVector<RankEntry> heap(const MyVector<RankEntry>& input) {
    MyMinHeap<RankEntry> queue;
    for (const auto& r : input) queue.push(-r.score, r, r.userID);
    MyVector<RankEntry> result;
    while (!queue.empty()) {
        result.push_back(queue.top().value);
        queue.pop();
    }
    return result;
}

inline bool same(const MyVector<RankEntry>& a, const MyVector<RankEntry>& b) {
    if (a.size() != b.size()) return false;
    for (int i = 0; i < a.size(); ++i)
        if (a[i].userID != b[i].userID || a[i].score != b[i].score) return false;
    return true;
}

inline bool ordered(const MyVector<RankEntry>& a) {
    for (int i = 1; i < a.size(); ++i) if (before(a[i], a[i-1])) return false;
    return true;
}
struct Measurement { double heapUs = 0, insertionUs = 0; bool correct = true; };
inline Measurement compare(const MyVector<RankEntry>& data, int repeats = 5) {
    if (repeats < 1) throw std::invalid_argument("Benchmark needs at least one repeat");
    Measurement m;
    // Warm up both sorts and alternate their timing order.
    auto h = heap(data), s = insertion(data);
    using Clock = std::chrono::steady_clock;
    for (int r = 0; r < repeats; ++r) {
        auto heapRun = [&]() {
            auto start = Clock::now();
            auto result = heap(data);
            auto end = Clock::now();
            m.heapUs += std::chrono::duration<double, std::micro>(end-start).count();
            h.swap(result);
        };
        auto insertionRun = [&]() {
            auto start = Clock::now();
            auto result = insertion(data);
            auto end = Clock::now();
            m.insertionUs += std::chrono::duration<double, std::micro>(end-start).count();
            s.swap(result);
        };
        if (r % 2 == 0) { heapRun(); insertionRun(); } else { insertionRun(); heapRun(); }
        m.correct = m.correct && same(h,s) && ordered(h) && h.size()==data.size();
    }
    m.heapUs /= repeats;
    m.insertionUs /= repeats;
    return m;
}

inline MyVector<RankEntry> sample(int n, int pattern) {
    MyVector<RankEntry> rows;
    unsigned state = 12345;
    for (int i = 0; i < n; ++i) {
        state = state * 1664525u + 1013904223u;
        double score = pattern==0 ? n-i : pattern==1 ? i : pattern==2 ? state%1000 : 10;
        rows.push_back(RankEntry(i+1,score));
    }
    return rows;
}

inline void printComparison(const MyVector<RankEntry>& current) {
    auto flags = std::cout.flags();
    auto precision = std::cout.precision();
    std::cout << "\n  Ranking comparison: same scores, ties by smaller user ID.\n"
              << "  Mean of 5 runs (microseconds); input preparation excluded.\n"
              << "  Allocation/copying inside each ranking algorithm included.\n"
              << "  Dataset             N        Heap     Insertion    Equal/sorted\n"
              << std::fixed << std::setprecision(2);
    auto row = [](const char* label, const MyVector<RankEntry>& data) {
        Measurement m = compare(data);
        std::cout << "  " << std::left << std::setw(17) << label << std::right << std::setw(6) << data.size()
            << std::setw(12) << m.heapUs << std::setw(12) << m.insertionUs << "    "
            << (m.correct ? "PASS" : "FAIL") << '\n';
    };
    if (current.size() <= 5000) row("Current users",current);
    else std::cout << "  Current-user comparison skipped above 5000 users (quadratic insertion cost).\n";
    int sizes[] = {100, 1000, 3000};
    const char* patterns[] = {"Already sorted", "Reverse sorted", "Mixed scores", "All ties"};
    for (int n : sizes) for (int p = 0; p < 4; ++p) row(patterns[p],sample(n,p));
    std::cout << "  Preferred for general large rankings: heap, O(n log n) worst-case time.\n"
              << "  Insertion: O(n^2) worst-case, O(n) on already ordered input.\n"
              << "  Insertion can win for small/sorted data. Both return O(n) output;\n"
              << "  heap also uses O(n) queue space. Timings vary by machine/build.\n";
    std::cout.flags(flags);
    std::cout.precision(precision);
}
}
