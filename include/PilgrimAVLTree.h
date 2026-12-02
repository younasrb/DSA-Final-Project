#ifndef PILGRIM_AVL_TREE_H
#define PILGRIM_AVL_TREE_H

#include <vector>

struct AVLNode {
    long long composite_key; // (age * 100000LL + pilgrim_id) guarantees uniqueness + age sort
    int age;
    int pilgrim_id;
    int vector_index;
    int height;
    AVLNode* left;
    AVLNode* right;
};

// Self-balancing AVL Tree indexing pilgrims by Age (with pilgrim_id tie-breaker).
// Supports O(log n) insertion/search and O(log n + k) range queries like [65, 85].
class PilgrimAVLTree {
private:
    AVLNode* root;
    int nodeCount;

    int getHeight(AVLNode* node) const;
    int getBalance(AVLNode* node) const;
    AVLNode* rightRotate(AVLNode* y);
    AVLNode* leftRotate(AVLNode* x);
    AVLNode* insertNode(AVLNode* node, long long key, int age, int pilgrim_id, int vector_index);
    void rangeSearchHelper(AVLNode* node, int minAge, int maxAge, std::vector<int>& outIndices) const;
    void destroyTree(AVLNode* node);

public:
    PilgrimAVLTree();
    ~PilgrimAVLTree();

    PilgrimAVLTree(const PilgrimAVLTree&) = delete;
    PilgrimAVLTree& operator=(const PilgrimAVLTree&) = delete;

    void clear();
    void insert(int age, int pilgrim_id, int vector_index);
    std::vector<int> rangeSearch(int minAge, int maxAge) const;
    int treeHeight() const;
    int size() const;
};

#endif
