#ifndef GATE_QUEUE_H
#define GATE_QUEUE_H

#include <string>
#include <vector>

struct GateEntry {
    int pilgrim_id;
    std::string full_name;
    std::string group_id;
    int target_location_id;
};

// Circular Array Queue implementing strict FIFO fairness for Hajj gate admission.
class GateQueue {
private:
    GateEntry* buffer;
    int capacity;
    int frontIdx;
    int rearIdx;
    int count;

public:
    GateQueue(int cap = 300);
    ~GateQueue();

    GateQueue(const GateQueue&) = delete;
    GateQueue& operator=(const GateQueue&) = delete;

    bool enqueue(const GateEntry& entry);
    GateEntry dequeue();
    GateEntry front() const;
    bool isEmpty() const;
    bool isFull() const;
    bool contains(int pilgrim_id) const;   // O(n) duplicate check before enqueue
    void clear();
    int size() const;
    void displayQueue(int maxToPrint = 10) const;
    std::vector<GateEntry> snapshot(int maxItems = 30) const;
};

#endif
