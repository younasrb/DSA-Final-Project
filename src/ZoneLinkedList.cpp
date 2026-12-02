#include "ZoneLinkedList.h"
#include <iostream>

ZoneRosterList::ZoneRosterList() : head(nullptr), tail(nullptr), count(0) {}

ZoneRosterList::~ZoneRosterList() {
    RosterNode* curr = head;
    while (curr != nullptr) {
        RosterNode* nxt = curr->next;
        delete curr;
        curr = nxt;
    }
    head = nullptr;
    tail = nullptr;
    count = 0;
}

void ZoneRosterList::insertBack(int pilgrim_id, const std::string& full_name, int risk_score) {
    RosterNode* node = new RosterNode{pilgrim_id, full_name, risk_score, tail, nullptr};
    if (tail == nullptr) {
        head = tail = node;
    } else {
        tail->next = node;
        tail = node;
    }
    ++count;
}

bool ZoneRosterList::removeById(int pilgrim_id) {
    RosterNode* curr = head;
    while (curr != nullptr) {
        if (curr->pilgrim_id == pilgrim_id) {
            if (curr->prev != nullptr) {
                curr->prev->next = curr->next;
            } else {
                head = curr->next;
            }
            if (curr->next != nullptr) {
                curr->next->prev = curr->prev;
            } else {
                tail = curr->prev;
            }
            delete curr;
            --count;
            return true;
        }
        curr = curr->next;
    }
    return false;
}

bool ZoneRosterList::contains(int pilgrim_id) const {
    RosterNode* curr = head;
    while (curr != nullptr) {
        if (curr->pilgrim_id == pilgrim_id) return true;
        curr = curr->next;
    }
    return false;
}

int ZoneRosterList::size() const {
    return count;
}

void ZoneRosterList::displayRoster(int maxToPrint) const {
    if (head == nullptr) {
        std::cout << "  (Zone roster is empty)\n";
        return;
    }
    RosterNode* curr = head;
    int printed = 0;
    while (curr != nullptr && printed < maxToPrint) {
        std::cout << "  - ID: " << curr->pilgrim_id
                  << " | Name: " << curr->full_name
                  << " | Risk: " << curr->risk_score << "/10\n";
        curr = curr->next;
        ++printed;
    }
    if (count > maxToPrint) {
        std::cout << "  ... and " << (count - maxToPrint) << " more pilgrims in this zone.\n";
    }
}

std::vector<RosterItem> ZoneRosterList::snapshot(int maxItems) const {
    std::vector<RosterItem> items;
    RosterNode* curr = head;
    while (curr != nullptr && static_cast<int>(items.size()) < maxItems) {
        items.push_back({curr->pilgrim_id, curr->full_name, curr->risk_score});
        curr = curr->next;
    }
    return items;
}
