#pragma once
// ============================================================================
//  Heap.h  -  array based binary MIN-HEAP (priority queue)
//  push O(log n)   pop (smallest first) O(log n)   top O(1)
//  Elements are ordered with operator<.
// ============================================================================
template <typename T>
class MinHeap {
private:
    T* data;
    int capacity;
    int n;
    MinHeap(const MinHeap&);
    MinHeap& operator=(const MinHeap&);

    void grow() {
        int newCap = capacity * 2;
        T* bigger = new T[newCap];
        for (int i = 0; i < n; ++i) bigger[i] = data[i];
        delete[] data;
        data = bigger;
        capacity = newCap;
    }
    void swapAt(int a, int b) { T t = data[a]; data[a] = data[b]; data[b] = t; }
    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (data[i] < data[parent]) { swapAt(i, parent); i = parent; }
            else break;
        }
    }
    void siftDown(int i) {
        while (true) {
            int l = 2 * i + 1, r = 2 * i + 2, smallest = i;
            if (l < n && data[l] < data[smallest]) smallest = l;
            if (r < n && data[r] < data[smallest]) smallest = r;
            if (smallest == i) break;
            swapAt(i, smallest);
            i = smallest;
        }
    }
public:
    MinHeap(int cap = 16) : data(new T[cap]), capacity(cap), n(0) {}
    ~MinHeap() { delete[] data; }

    bool isEmpty() const { return n == 0; }
    int size() const { return n; }

    void push(const T& v) {
        if (n == capacity) grow();
        data[n] = v;
        siftUp(n);
        n++;
    }
    bool pop(T& out) {
        if (n == 0) return false;
        out = data[0];
        data[0] = data[--n];
        if (n > 0) siftDown(0);
        return true;
    }
};
