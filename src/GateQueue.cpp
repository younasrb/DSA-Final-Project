#include "GateQueue.h"
#include <iostream>
#include <stdexcept>

GateQueue::GateQueue(int cap)
    : capacity(cap > 0 ? cap : 100), frontIdx(0), rearIdx(-1), count(0) {
    buffer = new GateEntry[capacity];
}

GateQueue::~GateQueue() {
    delete[] buffer;
}

bool GateQueue::enqueue(const GateEntry& entry) {
    if (isFull()) {
        return false;
    }
    rearIdx = (rearIdx + 1) % capacity;
    buffer[rearIdx] = entry;
    ++count;
    return true;
}

GateEntry GateQueue::dequeue() {
    if (isEmpty()) {
        throw std::runtime_error("GateQueue underflow: queue is empty");
    }
    GateEntry item = buffer[frontIdx];
    frontIdx = (frontIdx + 1) % capacity;
    --count;
    return item;
}

GateEntry GateQueue::front() const {
    if (isEmpty()) {
        throw std::runtime_error("GateQueue front: queue is empty");
    }
    return buffer[frontIdx];
}

bool GateQueue::isEmpty() const {
    return count == 0;
}

bool GateQueue::isFull() const {
    return count == capacity;
}

bool GateQueue::contains(int pilgrim_id) const {
    for (int i = 0; i < count; ++i) {
        if (buffer[(frontIdx + i) % capacity].pilgrim_id == pilgrim_id) return true;
    }
    return false;
}

void GateQueue::clear() {
    frontIdx = 0;
    rearIdx = -1;
    count = 0;
}

int GateQueue::size() const {
    return count;
}

void GateQueue::displayQueue(int maxToPrint) const {
    if (isEmpty()) {
        std::cout << "  (Gate queue is empty)\n";
        return;
    }
    int toShow = (count < maxToPrint) ? count : maxToPrint;
    for (int i = 0; i < toShow; ++i) {
        int idx = (frontIdx + i) % capacity;
        std::cout << "  #" << (i + 1)
                  << " | Pilgrim ID: " << buffer[idx].pilgrim_id
                  << " (" << buffer[idx].full_name << ")"
                  << " | Group: " << buffer[idx].group_id
                  << " -> Zone " << buffer[idx].target_location_id << "\n";
    }
    if (count > toShow) {
        std::cout << "  ... and " << (count - toShow) << " more waiting in queue.\n";
    }
}

std::vector<GateEntry> GateQueue::snapshot(int maxItems) const {
    std::vector<GateEntry> items;
    int toCopy = (count < maxItems) ? count : maxItems;
    for (int i = 0; i < toCopy; ++i) {
        int idx = (frontIdx + i) % capacity;
        items.push_back(buffer[idx]);
    }
    return items;
}
