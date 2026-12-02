#ifndef PILGRIM_HASH_TABLE_H
#define PILGRIM_HASH_TABLE_H

#include <string>

struct IntHashNode {
    int key_pilgrim_id;
    int vector_index;
    IntHashNode* next;
};

struct StrHashNode {
    std::string key_passport;
    int vector_index;
    StrHashNode* next;
};

// Custom Hash Table with Separate Chaining (prime bucket size = 1009).
// Provides O(1) average lookup by either integer pilgrim_id or string passport_no.
class PilgrimHashTable {
private:
    IntHashNode** idBuckets;
    StrHashNode** passportBuckets;
    int tableSize;
    int itemCount;

    int hashId(int pilgrim_id) const;
    int hashPassport(const std::string& passport_no) const;

public:
    PilgrimHashTable(int size = 1009);
    ~PilgrimHashTable();

    PilgrimHashTable(const PilgrimHashTable&) = delete;
    PilgrimHashTable& operator=(const PilgrimHashTable&) = delete;

    void clear();
    void insert(int pilgrim_id, const std::string& passport_no, int vector_index);
    int searchById(int pilgrim_id) const;                 // Returns vector index or -1
    int searchByPassport(const std::string& passport_no) const; // Returns vector index or -1
    double loadFactor() const;
    int maxChainLength() const;
    int size() const;
};

#endif
