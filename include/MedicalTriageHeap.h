#ifndef MEDICAL_TRIAGE_HEAP_H
#define MEDICAL_TRIAGE_HEAP_H

#include "Models.h"
#include <vector>

struct TriageItem {
    Incident incident;
    int pilgrim_age;
};

// Binary Min-Heap for emergency medical triage.
// Priority rule: smaller severity_rank comes first (1 = Critical, 5 = Minor).
// Tie-breaker: older pilgrim_age gets higher priority; then smaller incident_id.
class MedicalTriageHeap {
private:
    TriageItem* heapArray;
    int capacity;
    int currentSize;

    void heapifyUp(int index);
    void heapifyDown(int index);
    bool hasHigherPriority(const TriageItem& a, const TriageItem& b) const;
    void resize();

public:
    MedicalTriageHeap(int cap = 256);
    ~MedicalTriageHeap();

    MedicalTriageHeap(const MedicalTriageHeap&) = delete;
    MedicalTriageHeap& operator=(const MedicalTriageHeap&) = delete;

    void insert(const TriageItem& item);
    TriageItem extractMin();
    TriageItem peekMin() const;
    bool isEmpty() const;
    void clear();
    int size() const;
    void displayTopPending(int maxToPrint = 10) const;
    std::vector<TriageItem> snapshot(int maxItems = 20) const;
};

#endif
