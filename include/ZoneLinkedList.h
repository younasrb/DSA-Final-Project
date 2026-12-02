#ifndef ZONE_LINKED_LIST_H
#define ZONE_LINKED_LIST_H

#include <string>
#include <vector>

struct RosterNode {
    int pilgrim_id;
    std::string full_name;
    int risk_score;
    RosterNode* prev;
    RosterNode* next;
};

struct RosterItem {
    int pilgrim_id;
    std::string full_name;
    int risk_score;
};

// Doubly Linked List representing the active pilgrim roster inside a Hajj zone.
// Supports O(1) tail insertion when pilgrims check in and O(1) unlinking once found.
class ZoneRosterList {
private:
    RosterNode* head;
    RosterNode* tail;
    int count;

public:
    ZoneRosterList();
    ~ZoneRosterList();

    ZoneRosterList(const ZoneRosterList&) = delete;
    ZoneRosterList& operator=(const ZoneRosterList&) = delete;

    void insertBack(int pilgrim_id, const std::string& full_name, int risk_score);
    bool removeById(int pilgrim_id);
    bool contains(int pilgrim_id) const;
    int size() const;
    void displayRoster(int maxToPrint = 15) const;
    std::vector<RosterItem> snapshot(int maxItems = 50) const;
};

#endif
