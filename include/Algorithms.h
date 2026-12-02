#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include "Models.h"
#include <string>
#include <vector>

enum class SortKey {
    BY_PILGRIM_ID,
    BY_AGE,
    BY_RISK_SCORE
};

struct BenchmarkRow {
    std::string algorithm;
    double random_us;
    double sorted_us;
    double reverse_us;
    bool verified;
};

class Algorithms {
public:
    static bool comparePilgrims(const Pilgrim& a, const Pilgrim& b, SortKey key);

    // Custom Sorting Algorithms (no std::sort)
    static void insertionSort(std::vector<Pilgrim>& arr, SortKey key);
    static void mergeSort(std::vector<Pilgrim>& arr, SortKey key);
    static void quickSort(std::vector<Pilgrim>& arr, SortKey key);
    static void heapSort(std::vector<Pilgrim>& arr, SortKey key);

    static bool isSorted(const std::vector<Pilgrim>& arr, SortKey key);

    // Custom Searching Algorithms
    static int binarySearchById(const std::vector<Pilgrim>& sortedById, int targetId);
    static std::vector<int> linearSearchByNameOrNationality(const std::vector<Pilgrim>& arr, const std::string& query);

    // Chrono-based Sorting Benchmark across Random, Sorted, and Reverse-Sorted distributions
    static std::vector<BenchmarkRow> computeSortingBenchmark(const std::vector<Pilgrim>& masterPilgrims, SortKey key, int repeats = 50);
    static void runSortingBenchmark(const std::vector<Pilgrim>& masterPilgrims, SortKey key, int repeats = 50);

private:
    static void mergeSortHelper(std::vector<Pilgrim>& arr, int left, int right, SortKey key);
    static void merge(std::vector<Pilgrim>& arr, int left, int mid, int right, SortKey key);
    static void quickSortHelper(std::vector<Pilgrim>& arr, int low, int high, SortKey key);
    static int partition(std::vector<Pilgrim>& arr, int low, int high, SortKey key);
    static void heapify(std::vector<Pilgrim>& arr, int n, int rootIdx, SortKey key);
};

#endif
