#include "PilgrimAVLTree.h"
#include <algorithm>

PilgrimAVLTree::PilgrimAVLTree() : root(nullptr), nodeCount(0) {}

PilgrimAVLTree::~PilgrimAVLTree() {
    destroyTree(root);
}

void PilgrimAVLTree::clear() {
    destroyTree(root);
    root = nullptr;
    nodeCount = 0;
}

void PilgrimAVLTree::destroyTree(AVLNode* node) {
    if (node == nullptr) return;
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

int PilgrimAVLTree::getHeight(AVLNode* node) const {
    return (node == nullptr) ? 0 : node->height;
}

int PilgrimAVLTree::getBalance(AVLNode* node) const {
    return (node == nullptr) ? 0 : getHeight(node->left) - getHeight(node->right);
}

AVLNode* PilgrimAVLTree::rightRotate(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;

    x->right = y;
    y->left = T2;

    y->height = 1 + std::max(getHeight(y->left), getHeight(y->right));
    x->height = 1 + std::max(getHeight(x->left), getHeight(x->right));
    return x;
}

AVLNode* PilgrimAVLTree::leftRotate(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;

    y->left = x;
    x->right = T2;

    x->height = 1 + std::max(getHeight(x->left), getHeight(x->right));
    y->height = 1 + std::max(getHeight(y->left), getHeight(y->right));
    return y;
}

AVLNode* PilgrimAVLTree::insertNode(AVLNode* node, long long key, int age, int pilgrim_id, int vector_index) {
    if (node == nullptr) {
        ++nodeCount;
        return new AVLNode{key, age, pilgrim_id, vector_index, 1, nullptr, nullptr};
    }

    if (key < node->composite_key) {
        node->left = insertNode(node->left, key, age, pilgrim_id, vector_index);
    } else if (key > node->composite_key) {
        node->right = insertNode(node->right, key, age, pilgrim_id, vector_index);
    } else {
        node->vector_index = vector_index; // Update if exact same key
        return node;
    }

    node->height = 1 + std::max(getHeight(node->left), getHeight(node->right));
    int balance = getBalance(node);

    // 4 standard AVL rotation cases
    if (balance > 1 && key < node->left->composite_key) {
        return rightRotate(node); // Left-Left
    }
    if (balance < -1 && key > node->right->composite_key) {
        return leftRotate(node); // Right-Right
    }
    if (balance > 1 && key > node->left->composite_key) {
        node->left = leftRotate(node->left); // Left-Right
        return rightRotate(node);
    }
    if (balance < -1 && key < node->right->composite_key) {
        node->right = rightRotate(node->right); // Right-Left
        return leftRotate(node);
    }

    return node;
}

void PilgrimAVLTree::insert(int age, int pilgrim_id, int vector_index) {
    long long compositeKey = static_cast<long long>(age) * 100000LL + static_cast<long long>(pilgrim_id);
    root = insertNode(root, compositeKey, age, pilgrim_id, vector_index);
}

void PilgrimAVLTree::rangeSearchHelper(AVLNode* node, int minAge, int maxAge, std::vector<int>& outIndices) const {
    if (node == nullptr) return;

    // Only descend left if there could be nodes >= minAge
    if (node->age >= minAge) {
        rangeSearchHelper(node->left, minAge, maxAge, outIndices);
    }
    if (node->age >= minAge && node->age <= maxAge) {
        outIndices.push_back(node->vector_index);
    }
    // Only descend right if there could be nodes <= maxAge
    if (node->age <= maxAge) {
        rangeSearchHelper(node->right, minAge, maxAge, outIndices);
    }
}

std::vector<int> PilgrimAVLTree::rangeSearch(int minAge, int maxAge) const {
    std::vector<int> result;
    rangeSearchHelper(root, minAge, maxAge, result);
    return result;
}

int PilgrimAVLTree::treeHeight() const {
    return getHeight(root);
}

int PilgrimAVLTree::size() const {
    return nodeCount;
}
