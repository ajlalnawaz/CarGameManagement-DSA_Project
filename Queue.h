#pragma once
#include <iostream>
#include <string>
using namespace std;

// ============================================================================
//  Graph node (one cell of the maze)
// ============================================================================
class Node {
public:
    int value;      // -1 = Start, -2 = Finish, -3 = Obstacle, -4 = Power-up, 0 = empty
    int baseValue;  // value at generation time (used to reset a run / replay)
    int distance;   // distance from start node (9999 = unreached)
    bool car;
    bool visited;   // used by the DFS solvers
    int row, col;   // position inside the grid
    Node* left;
    Node* right;
    Node* bottom;
    Node* top;

    Node(int val) {
        car = false;
        visited = false;
        value = baseValue = val;
        distance = 9999;
        row = col = 0;
        left = right = bottom = top = nullptr;
    }
};

// ============================================================================
//  1) QUEUE USING A LINKED LIST  (of Node*)   -  used by Dijkstra / BFS
//     enqueue O(1)   dequeue O(1)   isEmpty O(1)
// ============================================================================
struct QueueNode {
    Node* data;
    QueueNode* next;

    QueueNode(Node* val) {
        data = val;
        next = nullptr;
    }
};

class Queue {
public:
    QueueNode* front;
    QueueNode* rear;

    Queue() { front = rear = nullptr; }
    ~Queue() { while (!isEmpty()) dequeue(); }

    void enqueue(Node* val) {
        QueueNode* newNode = new QueueNode(val);
        if (isEmpty()) {
            front = rear = newNode;
        }
        else {
            rear->next = newNode;
            rear = newNode;
        }
    }

    Node* dequeue() {
        if (!isEmpty()) {
            QueueNode* temp = front;
            Node* val = temp->data;
            front = front->next;
            if (front == nullptr) rear = nullptr;   // queue became empty
            delete temp;
            return val;
        }
        return nullptr;
    }

    bool isEmpty() { return front == nullptr; }

private:
    Queue(const Queue&);              // not copyable (owns raw nodes)
    Queue& operator=(const Queue&);
};

// ============================================================================
//  2) QUEUE USING AN ARRAY  (circular / ring buffer)
//     Fixed capacity.  enqueue O(1)   dequeue O(1)   no shifting of elements.
//     Used for the "recent events" log on the game screen.
// ============================================================================
template <typename T>
class ArrayQueue {
private:
    T* data;
    int capacity;
    int frontIdx;   // index of the oldest element
    int count;
    ArrayQueue(const ArrayQueue&);
    ArrayQueue& operator=(const ArrayQueue&);
public:
    ArrayQueue(int cap = 8) {
        capacity = cap;
        data = new T[capacity];
        frontIdx = 0;
        count = 0;
    }
    ~ArrayQueue() { delete[] data; }

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == capacity; }
    int size() const { return count; }

    bool enqueue(const T& val) {
        if (isFull()) return false;
        data[(frontIdx + count) % capacity] = val;   // wrap around the end of the array
        count++;
        return true;
    }

    bool dequeue(T& out) {
        if (isEmpty()) return false;
        out = data[frontIdx];
        frontIdx = (frontIdx + 1) % capacity;
        count--;
        return true;
    }

    // i-th element counting from the oldest (0) to the newest (size-1)
    const T& at(int i) const { return data[(frontIdx + i) % capacity]; }

    void clear() { frontIdx = 0; count = 0; }
};
