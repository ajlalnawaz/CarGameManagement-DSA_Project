#pragma once
#include <iostream>
#include <string>
#include <chrono>
#include <thread>

using namespace std;

// ============================================================================
//  1) SINGLY LINKED LIST  -  EventTracker
//     Records obstacle / power-up events during a race so the time penalties can be applied.
//     addEvent O(1) (insert at head)    calculateDuration O(n)
// ============================================================================
struct EventNode {
    string eventType;  // "powerup" or "obstacle"
    chrono::high_resolution_clock::time_point eventTime;  // time when the event occurred
    EventNode* next;
};

class EventTracker {
private:
    EventNode* head;
    EventTracker(const EventTracker&);
    EventTracker& operator=(const EventTracker&);
public:
    EventTracker() { head = nullptr; }
    ~EventTracker() { freeEventList(); }

    void addEvent(string eventType) {
        EventNode* newNode = new EventNode;
        newNode->eventType = eventType;
        newNode->eventTime = chrono::high_resolution_clock::now();
        newNode->next = head;
        head = newNode;         // latest in front
    }

    // +2 seconds per obstacle, -2 seconds per power-up
    chrono::duration<double> calculateDuration() {
        int obscount = 0;
        int powcount = 0;

        EventNode* currentEvent = head;
        while (currentEvent != nullptr) {
            if (currentEvent->eventType == "obstacle") obscount++;
            if (currentEvent->eventType == "powerup")  powcount++;
            currentEvent = currentEvent->next;
        }

        chrono::duration<double> duration = chrono::duration<double>::zero();
        duration = duration + chrono::seconds(obscount * 2);
        duration = duration - chrono::seconds(powcount * 2);
        return duration;
    }

    void freeEventList() {
        EventNode* currentEvent = head;
        while (currentEvent != nullptr) {
            EventNode* nextEvent = currentEvent->next;
            delete currentEvent;
            currentEvent = nextEvent;
        }
        head = nullptr;   // safe to call twice (destructor calls it again)
    }
};

// ============================================================================
//  2) CIRCULAR LINKED LIST  -  CircularList<T>
//     The last node points back to the first one, so browsing never "falls off"
//     the end: pressing Right after the last car wraps around to the first car
//     (used by the car showroom).
//     add O(1)   next O(1)   previous O(n) (singly linked, so we walk round)
//  (The doubly linked list used for the race history lives in DList.h.)
// ============================================================================
template <typename T>
class CircularList {
private:
    struct N {
        T data;
        N* next;
        N(const T& d) : data(d), next(nullptr) {}
    };
    N* tail;        // tail->next is the head, which makes the list circular
    N* cur;
    int count;
    CircularList(const CircularList&);
    CircularList& operator=(const CircularList&);
public:
    CircularList() : tail(nullptr), cur(nullptr), count(0) {}
    ~CircularList() {
        if (tail == nullptr) return;
        N* n = tail->next;
        tail->next = nullptr;            // break the circle, then delete like a normal list
        while (n != nullptr) { N* nx = n->next; delete n; n = nx; }
    }

    void add(const T& v) {
        N* n = new N(v);
        if (tail == nullptr) { n->next = n; tail = cur = n; }    // a single node points to itself
        else { n->next = tail->next; tail->next = n; tail = n; }
        count++;
    }
    int size() const { return count; }
    T& current() { return cur->data; }
    void next() { if (cur) cur = cur->next; }
    void previous() {
        if (!cur) return;
        N* p = cur;
        while (p->next != cur) p = p->next;
        cur = p;
    }
};
