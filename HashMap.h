#pragma once
// ============================================================================
//  HashMap.h  -  hash table with separate chaining (linked-list buckets)
//  put / get / remove : average O(1), worst case O(n) when everything collides.
//  The table doubles and re-hashes when the load factor goes above 0.75.
// ============================================================================
#include <string>
using namespace std;

template <typename V>
class HashMap {
private:
    struct Entry {
        string key;
        V value;
        Entry* next;
        Entry(const string& k, const V& v) : key(k), value(v), next(nullptr) {}
    };

    Entry** buckets;
    int capacity;
    int count;
    HashMap(const HashMap&);
    HashMap& operator=(const HashMap&);

    // djb2 string hash
    unsigned long hashOf(const string& key) const {
        unsigned long h = 5381;
        for (size_t i = 0; i < key.size(); ++i)
            h = ((h << 5) + h) + (unsigned char)key[i];     // h * 33 + c
        return h;
    }

    void rehash() {
        int oldCap = capacity;
        Entry** old = buckets;
        capacity = capacity * 2 + 1;
        buckets = new Entry*[capacity];
        for (int i = 0; i < capacity; ++i) buckets[i] = nullptr;
        for (int i = 0; i < oldCap; ++i) {
            Entry* e = old[i];
            while (e != nullptr) {
                Entry* nx = e->next;
                unsigned long idx = hashOf(e->key) % capacity;
                e->next = buckets[idx];
                buckets[idx] = e;
                e = nx;
            }
        }
        delete[] old;
    }

public:
    HashMap(int cap = 31) {
        capacity = cap;
        count = 0;
        buckets = new Entry*[capacity];
        for (int i = 0; i < capacity; ++i) buckets[i] = nullptr;
    }
    ~HashMap() {
        for (int i = 0; i < capacity; ++i) {
            Entry* e = buckets[i];
            while (e != nullptr) { Entry* nx = e->next; delete e; e = nx; }
        }
        delete[] buckets;
    }

    int size() const { return count; }
    int bucketCount() const { return capacity; }

    // returns a pointer to the stored value, or nullptr when the key is absent
    V* get(const string& key) {
        Entry* e = buckets[hashOf(key) % capacity];
        while (e != nullptr) {
            if (e->key == key) return &e->value;
            e = e->next;
        }
        return nullptr;
    }

    // insert a new key, or overwrite the value of an existing key
    void put(const string& key, const V& value) {
        V* existing = get(key);
        if (existing != nullptr) { *existing = value; return; }
        if ((double)(count + 1) / capacity > 0.75) rehash();
        unsigned long idx = hashOf(key) % capacity;
        Entry* e = new Entry(key, value);
        e->next = buckets[idx];
        buckets[idx] = e;
        count++;
    }

    bool remove(const string& key) {
        unsigned long idx = hashOf(key) % capacity;
        Entry* e = buckets[idx];
        Entry* prev = nullptr;
        while (e != nullptr) {
            if (e->key == key) {
                if (prev) prev->next = e->next; else buckets[idx] = e->next;
                delete e;
                count--;
                return true;
            }
            prev = e;
            e = e->next;
        }
        return false;
    }

    // length of the longest chain (a quick measure of how many collisions happened)
    int longestChain() const {
        int best = 0;
        for (int i = 0; i < capacity; ++i) {
            int len = 0;
            for (Entry* e = buckets[i]; e != nullptr; e = e->next) len++;
            if (len > best) best = len;
        }
        return best;
    }
};
