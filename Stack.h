#pragma once
#include <iostream>
#include <string>
using namespace std;

// ============================================================================
//  1) STACK USING A LINKED LIST (of strings)
//     push O(1)   pop O(1)   -  used to rebuild the shortest path (finish -> start)
// ============================================================================
struct StackNode {
    string data;
    StackNode* next;

    StackNode(const string& val) {
        data = val;
        next = nullptr;
    }
};

class StringStack {
public:
    StackNode* top;
    StringStack() { top = nullptr; }
    ~StringStack() { clear(); }

    void push(const string& val) {
        StackNode* newNode = new StackNode(val);
        newNode->next = top;
        top = newNode;
    }

    string pop() {
        if (!isEmpty()) {
            StackNode* temp = top;
            string val = temp->data;
            top = top->next;
            delete temp;            // (the old version leaked every popped node)
            return val;
        }
        return "";   // stack is empty
    }

    bool isEmpty() { return top == nullptr; }
    void clear() { while (!isEmpty()) pop(); }

private:
    StringStack(const StringStack&);
    StringStack& operator=(const StringStack&);
};

// ============================================================================
//  2) STACK USING A DYNAMIC ARRAY
//     push O(1) amortised (array doubles when full)   pop O(1)   peek O(1)
//     Used by the iterative depth-first-search solver.
// ============================================================================
template <typename T>
class ArrayStack {
private:
    T* data;
    int capacity;
    int topIdx;     // index of the next free slot
    ArrayStack(const ArrayStack&);
    ArrayStack& operator=(const ArrayStack&);

    void grow() {
        int newCap = capacity * 2;
        T* bigger = new T[newCap];
        for (int i = 0; i < topIdx; ++i) bigger[i] = data[i];
        delete[] data;
        data = bigger;
        capacity = newCap;
    }
public:
    ArrayStack(int cap = 16) {
        capacity = cap;
        data = new T[capacity];
        topIdx = 0;
    }
    ~ArrayStack() { delete[] data; }

    bool isEmpty() const { return topIdx == 0; }
    int size() const { return topIdx; }

    void push(const T& val) {
        if (topIdx == capacity) grow();
        data[topIdx++] = val;
    }

    bool pop(T& out) {
        if (isEmpty()) return false;
        out = data[--topIdx];
        return true;
    }

    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = data[topIdx - 1];
        return true;
    }

    void clear() { topIdx = 0; }
};
