#ifndef CUSTOM_STACK_H
#define CUSTOM_STACK_H

#include <stdexcept>

template <typename T>
struct StackNode {
    T data;
    StackNode<T>* next;
};

// Custom LIFO Stack implemented with a singly linked list.
// Used for (1) Operator Action Undo and (2) Reversing Dijkstra's parent chain.
template <typename T>
class CustomStack {
private:
    StackNode<T>* topNode;
    int count;

public:
    CustomStack() : topNode(nullptr), count(0) {}

    ~CustomStack() {
        while (!isEmpty()) {
            pop();
        }
    }

    CustomStack(const CustomStack&) = delete;
    CustomStack& operator=(const CustomStack&) = delete;

    void push(const T& item) {
        StackNode<T>* node = new StackNode<T>{item, topNode};
        topNode = node;
        ++count;
    }

    T pop() {
        if (isEmpty()) {
            throw std::runtime_error("CustomStack underflow: stack is empty");
        }
        StackNode<T>* temp = topNode;
        T value = temp->data;
        topNode = topNode->next;
        delete temp;
        --count;
        return value;
    }

    T peek() const {
        if (isEmpty()) {
            throw std::runtime_error("CustomStack peek: stack is empty");
        }
        return topNode->data;
    }

    bool isEmpty() const {
        return topNode == nullptr;
    }

    void clear() {
        while (!isEmpty()) {
            pop();
        }
    }

    int size() const {
        return count;
    }
};

#endif
