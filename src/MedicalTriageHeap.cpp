#include "MedicalTriageHeap.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <utility>

MedicalTriageHeap::MedicalTriageHeap(int cap)
    : capacity(cap > 0 ? cap : 64), currentSize(0) {
    heapArray = new TriageItem[capacity];
}

MedicalTriageHeap::~MedicalTriageHeap() {
    delete[] heapArray;
}

void MedicalTriageHeap::resize() {
    int newCap = capacity * 2;
    TriageItem* nextArr = new TriageItem[newCap];
    for (int i = 0; i < currentSize; ++i) {
        nextArr[i] = heapArray[i];
    }
    delete[] heapArray;
    heapArray = nextArr;
    capacity = newCap;
}

bool MedicalTriageHeap::hasHigherPriority(const TriageItem& a, const TriageItem& b) const {
    if (a.incident.severity_rank != b.incident.severity_rank) {
        return a.incident.severity_rank < b.incident.severity_rank;
    }
    if (a.pilgrim_age != b.pilgrim_age) {
        return a.pilgrim_age > b.pilgrim_age; // Elderly tie-breaker
    }
    return a.incident.incident_id < b.incident.incident_id;
}

void MedicalTriageHeap::heapifyUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (hasHigherPriority(heapArray[index], heapArray[parent])) {
            std::swap(heapArray[index], heapArray[parent]);
            index = parent;
        } else {
            break;
        }
    }
}

void MedicalTriageHeap::heapifyDown(int index) {
    while (true) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int best = index;

        if (left < currentSize && hasHigherPriority(heapArray[left], heapArray[best])) {
            best = left;
        }
        if (right < currentSize && hasHigherPriority(heapArray[right], heapArray[best])) {
            best = right;
        }

        if (best != index) {
            std::swap(heapArray[index], heapArray[best]);
            index = best;
        } else {
            break;
        }
    }
}

void MedicalTriageHeap::insert(const TriageItem& item) {
    if (currentSize == capacity) {
        resize();
    }
    heapArray[currentSize] = item;
    heapifyUp(currentSize);
    ++currentSize;
}

TriageItem MedicalTriageHeap::extractMin() {
    if (isEmpty()) {
        throw std::runtime_error("MedicalTriageHeap underflow: no pending incidents");
    }
    TriageItem top = heapArray[0];
    heapArray[0] = heapArray[currentSize - 1];
    --currentSize;
    if (currentSize > 0) {
        heapifyDown(0);
    }
    return top;
}

TriageItem MedicalTriageHeap::peekMin() const {
    if (isEmpty()) {
        throw std::runtime_error("MedicalTriageHeap peek: heap is empty");
    }
    return heapArray[0];
}

void MedicalTriageHeap::clear() {
    currentSize = 0;
}

bool MedicalTriageHeap::isEmpty() const {
    return currentSize == 0;
}

int MedicalTriageHeap::size() const {
    return currentSize;
}

void MedicalTriageHeap::displayTopPending(int maxToPrint) const {
    if (isEmpty()) {
        std::cout << "  (No pending medical incidents in triage queue)\n";
        return;
    }
    std::cout << "  Highest-Priority Case at Root:\n"
              << "    Incident #" << heapArray[0].incident.incident_id
              << " | Type: " << heapArray[0].incident.incident_type
              << " | Severity: " << heapArray[0].incident.severity_rank
              << " | Pilgrim ID: " << heapArray[0].incident.pilgrim_id
              << " (Age " << heapArray[0].pilgrim_age << ")"
              << " | Zone: " << heapArray[0].incident.location_id << "\n";
    int limit = (currentSize < maxToPrint) ? currentSize : maxToPrint;
    std::cout << "  Heap array preview (first " << limit << " of " << currentSize << " nodes):\n";
    for (int i = 0; i < limit; ++i) {
        std::cout << "    [" << i << "] Inc#" << heapArray[i].incident.incident_id
                  << " | Sev " << heapArray[i].incident.severity_rank
                  << " | Age " << heapArray[i].pilgrim_age
                  << " | " << heapArray[i].incident.incident_type << "\n";
    }
}

std::vector<TriageItem> MedicalTriageHeap::snapshot(int maxItems) const {
    std::vector<TriageItem> items;
    items.reserve(currentSize);
    for (int i = 0; i < currentSize; ++i) {
        items.push_back(heapArray[i]);
    }
    std::sort(items.begin(), items.end(), [this](const TriageItem& a, const TriageItem& b) {
        return hasHigherPriority(a, b);
    });
    if (static_cast<int>(items.size()) > maxItems) {
        items.resize(maxItems);
    }
    return items;
}
