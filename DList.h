#pragma once
// ============================================================================
//  DList.h  -  generic DOUBLY LINKED LIST
//  append O(1) (tail pointer)    forward / backward traversal O(n)
//  Used for the global race history: oldest -> newest or newest -> oldest.
// ============================================================================
template <typename T>
class DList {
public:
    struct Node {
        T data;
        Node* prev;
        Node* next;
        Node(const T& d) : data(d), prev(nullptr), next(nullptr) {}
    };
private:
    Node* head;
    Node* tail;
    int count;
    DList(const DList&);
    DList& operator=(const DList&);
public:
    DList() : head(nullptr), tail(nullptr), count(0) {}
    ~DList() { clear(); }

    int size() const { return count; }
    Node* first() const { return head; }
    Node* last() const { return tail; }

    void append(const T& v) {
        Node* n = new Node(v);
        n->prev = tail;
        if (tail) tail->next = n; else head = n;
        tail = n;
        count++;
    }
    void clear() {
        while (head) { Node* nx = head->next; delete head; head = nx; }
        tail = nullptr;
        count = 0;
    }
    template <typename F>
    void forEach(F f) const { for (Node* n = head; n; n = n->next) f(n->data); }
};
