#include "Algorithms.h"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <utility>

bool Algorithms::comparePilgrims(const Pilgrim& a, const Pilgrim& b, SortKey key) {
    if (key == SortKey::BY_PILGRIM_ID) {
        return a.pilgrim_id < b.pilgrim_id;
    }
    if (key == SortKey::BY_AGE) {
        if (a.age != b.age) return a.age < b.age;
        return a.pilgrim_id < b.pilgrim_id;
    }
    // BY_RISK_SCORE
    if (a.risk_score != b.risk_score) return a.risk_score < b.risk_score;
    return a.pilgrim_id < b.pilgrim_id;
}

void Algorithms::insertionSort(std::vector<Pilgrim>& arr, SortKey key) {
    int n = static_cast<int>(arr.size());
    for (int i = 1; i < n; ++i) {
        Pilgrim current = arr[i];
        int j = i - 1;
        while (j >= 0 && comparePilgrims(current, arr[j], key)) {
            arr[j + 1] = arr[j];
            --j;
        }
        arr[j + 1] = current;
    }
}

void Algorithms::merge(std::vector<Pilgrim>& arr, int left, int mid, int right, SortKey key) {
    int n1 = mid - left + 1;
    int n2 = right - mid;

    std::vector<Pilgrim> L(n1), R(n2);
    for (int i = 0; i < n1; ++i) L[i] = arr[left + i];
    for (int j = 0; j < n2; ++j) R[j] = arr[mid + 1 + j];

    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        if (!comparePilgrims(R[j], L[i], key)) {
            arr[k++] = L[i++];
        } else {
            arr[k++] = R[j++];
        }
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
}

void Algorithms::mergeSortHelper(std::vector<Pilgrim>& arr, int left, int right, SortKey key) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortHelper(arr, left, mid, key);
    mergeSortHelper(arr, mid + 1, right, key);
    merge(arr, left, mid, right, key);
}

void Algorithms::mergeSort(std::vector<Pilgrim>& arr, SortKey key) {
    if (arr.size() <= 1) return;
    mergeSortHelper(arr, 0, static_cast<int>(arr.size()) - 1, key);
}

int Algorithms::partition(std::vector<Pilgrim>& arr, int low, int high, SortKey key) {
    // Median-of-three pivot: avoids the O(n^2) worst case of "always pick last element"
    // on already-sorted / reverse-sorted input. The median is moved to arr[high] first.
    int mid = low + (high - low) / 2;
    if (comparePilgrims(arr[mid], arr[low], key)) std::swap(arr[mid], arr[low]);
    if (comparePilgrims(arr[high], arr[low], key)) std::swap(arr[high], arr[low]);
    if (comparePilgrims(arr[high], arr[mid], key)) std::swap(arr[high], arr[mid]);
    std::swap(arr[mid], arr[high]); // median now at arr[high]

    Pilgrim pivot = arr[high];
    int i = low - 1;
    for (int j = low; j < high; ++j) {
        if (comparePilgrims(arr[j], pivot, key)) {
            ++i;
            std::swap(arr[i], arr[j]);
        }
    }
    std::swap(arr[i + 1], arr[high]);
    return i + 1;
}

void Algorithms::quickSortHelper(std::vector<Pilgrim>& arr, int low, int high, SortKey key) {
    // Recurse into the smaller half, loop on the larger half -> recursion depth stays O(log n)
    while (low < high) {
        int pi = partition(arr, low, high, key);
        if (pi - low < high - pi) {
            quickSortHelper(arr, low, pi - 1, key);
            low = pi + 1;
        } else {
            quickSortHelper(arr, pi + 1, high, key);
            high = pi - 1;
        }
    }
}

void Algorithms::quickSort(std::vector<Pilgrim>& arr, SortKey key) {
    if (arr.size() <= 1) return;
    quickSortHelper(arr, 0, static_cast<int>(arr.size()) - 1, key);
}

void Algorithms::heapify(std::vector<Pilgrim>& arr, int n, int rootIdx, SortKey key) {
    int largest = rootIdx;
    int left = 2 * rootIdx + 1;
    int right = 2 * rootIdx + 2;

    if (left < n && comparePilgrims(arr[largest], arr[left], key)) {
        largest = left;
    }
    if (right < n && comparePilgrims(arr[largest], arr[right], key)) {
        largest = right;
    }
    if (largest != rootIdx) {
        std::swap(arr[rootIdx], arr[largest]);
        heapify(arr, n, largest, key);
    }
}

void Algorithms::heapSort(std::vector<Pilgrim>& arr, SortKey key) {
    int n = static_cast<int>(arr.size());
    for (int i = n / 2 - 1; i >= 0; --i) {
        heapify(arr, n, i, key);
    }
    for (int i = n - 1; i > 0; --i) {
        std::swap(arr[0], arr[i]);
        heapify(arr, i, 0, key);
    }
}

bool Algorithms::isSorted(const std::vector<Pilgrim>& arr, SortKey key) {
    for (size_t i = 1; i < arr.size(); ++i) {
        if (comparePilgrims(arr[i], arr[i - 1], key)) {
            return false;
        }
    }
    return true;
}

int Algorithms::binarySearchById(const std::vector<Pilgrim>& sortedById, int targetId) {
    int low = 0;
    int high = static_cast<int>(sortedById.size()) - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (sortedById[mid].pilgrim_id == targetId) return mid;
        if (sortedById[mid].pilgrim_id < targetId) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

std::vector<int> Algorithms::linearSearchByNameOrNationality(const std::vector<Pilgrim>& arr, const std::string& query) {
    std::vector<int> matches;
    for (size_t i = 0; i < arr.size(); ++i) {
        if (arr[i].full_name.find(query) != std::string::npos ||
            arr[i].nationality.find(query) != std::string::npos) {
            matches.push_back(static_cast<int>(i));
        }
    }
    return matches;
}

std::vector<BenchmarkRow> Algorithms::computeSortingBenchmark(const std::vector<Pilgrim>& masterPilgrims, SortKey key, int repeats) {
    std::vector<BenchmarkRow> rows;
    if (masterPilgrims.empty()) return rows;

    std::vector<Pilgrim> sortedInput = masterPilgrims;
    mergeSort(sortedInput, key);

    std::vector<Pilgrim> reverseInput = sortedInput;
    std::reverse(reverseInput.begin(), reverseInput.end());

    std::vector<Pilgrim> randomInput = masterPilgrims;
    std::mt19937 rng(42);
    std::shuffle(randomInput.begin(), randomInput.end(), rng);

    struct AlgoEntry {
        const char* name;
        void (*fn)(std::vector<Pilgrim>&, SortKey);
    };
    AlgoEntry algos[4] = {
        {"Insertion Sort", Algorithms::insertionSort},
        {"Merge Sort",     Algorithms::mergeSort},
        {"Quick Sort",     Algorithms::quickSort},
        {"Heap Sort",      Algorithms::heapSort}
    };

    const std::vector<Pilgrim>* dists[3] = {&randomInput, &sortedInput, &reverseInput};

    for (const auto& algo : algos) {
        double times[3] = {0.0, 0.0, 0.0};
        bool okAll = true;
        for (int d = 0; d < 3; ++d) {
            long long totalNs = 0;
            for (int r = 0; r < repeats; ++r) {
                std::vector<Pilgrim> copyVec = *(dists[d]);
                auto tStart = std::chrono::steady_clock::now();
                algo.fn(copyVec, key);
                auto tEnd = std::chrono::steady_clock::now();
                totalNs += std::chrono::duration_cast<std::chrono::nanoseconds>(tEnd - tStart).count();
                if (r == 0 && !isSorted(copyVec, key)) okAll = false;
            }
            times[d] = (static_cast<double>(totalNs) / repeats) / 1000.0;
        }
        rows.push_back({algo.name, times[0], times[1], times[2], okAll});
    }
    return rows;
}

void Algorithms::runSortingBenchmark(const std::vector<Pilgrim>& masterPilgrims, SortKey key, int repeats) {
    if (masterPilgrims.empty()) {
        std::cout << "[WARN] No pilgrim data loaded for benchmark.\n";
        return;
    }

    std::vector<BenchmarkRow> rows = computeSortingBenchmark(masterPilgrims, key, repeats);

    std::cout << "\n====================================================================\n";
    std::cout << "  SORTING BENCHMARK (n = " << masterPilgrims.size()
              << " records, averaged over " << repeats << " runs)\n";
    std::cout << "====================================================================\n";
    std::cout << std::left << std::setw(18) << "Algorithm"
              << std::setw(18) << "Random (us)"
              << std::setw(18) << "Sorted (us)"
              << std::setw(18) << "Reverse (us)" << "\n";
    std::cout << std::string(72, '-') << "\n";

    for (const auto& row : rows) {
        double vals[3] = {row.random_us, row.sorted_us, row.reverse_us};
        std::cout << std::left << std::setw(18) << row.algorithm;
        for (int i = 0; i < 3; ++i) {
            std::ostringstream cell;
            cell << std::fixed << std::setprecision(1) << vals[i] << (row.verified ? "" : " (ERR)");
            std::cout << std::setw(18) << cell.str();
        }
        std::cout << "\n";
    }
    std::cout << "====================================================================\n";
}
