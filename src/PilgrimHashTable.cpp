#include "PilgrimHashTable.h"

PilgrimHashTable::PilgrimHashTable(int size)
    : tableSize(size > 10 ? size : 1009), itemCount(0) {
    idBuckets = new IntHashNode*[tableSize];
    passportBuckets = new StrHashNode*[tableSize];
    for (int i = 0; i < tableSize; ++i) {
        idBuckets[i] = nullptr;
        passportBuckets[i] = nullptr;
    }
}

PilgrimHashTable::~PilgrimHashTable() {
    clear();
    delete[] idBuckets;
    delete[] passportBuckets;
}

void PilgrimHashTable::clear() {
    for (int i = 0; i < tableSize; ++i) {
        IntHashNode* currId = idBuckets[i];
        while (currId != nullptr) {
            IntHashNode* nxt = currId->next;
            delete currId;
            currId = nxt;
        }
        idBuckets[i] = nullptr;

        StrHashNode* currPass = passportBuckets[i];
        while (currPass != nullptr) {
            StrHashNode* nxt = currPass->next;
            delete currPass;
            currPass = nxt;
        }
        passportBuckets[i] = nullptr;
    }
    itemCount = 0;
}

int PilgrimHashTable::hashId(int pilgrim_id) const {
    long long h = pilgrim_id;
    if (h < 0) h = -h;
    return static_cast<int>(h % tableSize);
}

int PilgrimHashTable::hashPassport(const std::string& passport_no) const {
    // Polynomial rolling hash (prime base 31)
    unsigned long long hash = 0;
    for (char ch : passport_no) {
        hash = hash * 31ULL + static_cast<unsigned char>(ch);
    }
    return static_cast<int>(hash % static_cast<unsigned long long>(tableSize));
}

void PilgrimHashTable::insert(int pilgrim_id, const std::string& passport_no, int vector_index) {
    int idIdx = hashId(pilgrim_id);
    IntHashNode* currId = idBuckets[idIdx];
    while (currId != nullptr) {
        if (currId->key_pilgrim_id == pilgrim_id) {
            currId->vector_index = vector_index;
            break;
        }
        currId = currId->next;
    }
    if (currId == nullptr) {
        idBuckets[idIdx] = new IntHashNode{pilgrim_id, vector_index, idBuckets[idIdx]};
        ++itemCount;
    }

    int passIdx = hashPassport(passport_no);
    StrHashNode* currPass = passportBuckets[passIdx];
    while (currPass != nullptr) {
        if (currPass->key_passport == passport_no) {
            currPass->vector_index = vector_index;
            return;
        }
        currPass = currPass->next;
    }
    passportBuckets[passIdx] = new StrHashNode{passport_no, vector_index, passportBuckets[passIdx]};
}

int PilgrimHashTable::searchById(int pilgrim_id) const {
    int idx = hashId(pilgrim_id);
    IntHashNode* curr = idBuckets[idx];
    while (curr != nullptr) {
        if (curr->key_pilgrim_id == pilgrim_id) {
            return curr->vector_index;
        }
        curr = curr->next;
    }
    return -1;
}

int PilgrimHashTable::searchByPassport(const std::string& passport_no) const {
    int idx = hashPassport(passport_no);
    StrHashNode* curr = passportBuckets[idx];
    while (curr != nullptr) {
        if (curr->key_passport == passport_no) {
            return curr->vector_index;
        }
        curr = curr->next;
    }
    return -1;
}

double PilgrimHashTable::loadFactor() const {
    return static_cast<double>(itemCount) / static_cast<double>(tableSize);
}

int PilgrimHashTable::maxChainLength() const {
    int longest = 0;
    for (int i = 0; i < tableSize; ++i) {
        int len = 0;
        IntHashNode* curr = idBuckets[i];
        while (curr != nullptr) {
            ++len;
            curr = curr->next;
        }
        if (len > longest) longest = len;
    }
    return longest;
}

int PilgrimHashTable::size() const {
    return itemCount;
}
