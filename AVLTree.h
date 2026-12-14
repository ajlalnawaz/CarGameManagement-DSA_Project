#pragma once
// ============================================================================
//  AVLTree.h  -  self-balancing binary search tree, keyed by the int member `id`
//  of the stored record.  After every insert / delete the tree rebalances itself
//  with rotations so that the heights of the two children of any node differ by
//  at most 1.  That keeps the height at O(log n):
//     insert / find / remove : O(log n) guaranteed      in-order walk : O(n)
// ============================================================================
template <typename T>
class AVLTree {
private:
    struct N {
        T data;
        N* left;
        N* right;
        int height;
        N(const T& d) : data(d), left(nullptr), right(nullptr), height(1) {}
    };
    N* root;
    int count;
    AVLTree(const AVLTree&);
    AVLTree& operator=(const AVLTree&);

    static int h(N* n) { return n ? n->height : 0; }
    static void update(N* n) { int l = h(n->left), r = h(n->right); n->height = 1 + (l > r ? l : r); }

    static N* rotateRight(N* y) {
        N* x = y->left;
        y->left = x->right;
        x->right = y;
        update(y); update(x);          // child first, then the new subtree root
        return x;
    }
    static N* rotateLeft(N* x) {
        N* y = x->right;
        x->right = y->left;
        y->left = x;
        update(x); update(y);
        return y;
    }
    static N* rebalance(N* n) {
        update(n);
        int bf = h(n->left) - h(n->right);               // balance factor
        if (bf > 1) {                                    // left heavy
            if (h(n->left->left) < h(n->left->right)) n->left = rotateLeft(n->left);   // left-right case
            return rotateRight(n);
        }
        if (bf < -1) {                                   // right heavy
            if (h(n->right->right) < h(n->right->left)) n->right = rotateRight(n->right); // right-left case
            return rotateLeft(n);
        }
        return n;
    }

    N* insertRec(N* n, const T& v, bool& added) {
        if (n == nullptr) { added = true; return new N(v); }
        if (v.id < n->data.id) n->left = insertRec(n->left, v, added);
        else if (v.id > n->data.id) n->right = insertRec(n->right, v, added);
        else { added = false; return n; }                // ids are unique
        return rebalance(n);
    }

    N* removeRec(N* n, int id, bool& removed) {
        if (n == nullptr) return nullptr;
        if (id < n->data.id) n->left = removeRec(n->left, id, removed);
        else if (id > n->data.id) n->right = removeRec(n->right, id, removed);
        else {
            removed = true;
            if (n->left == nullptr || n->right == nullptr) {      // 0 or 1 child
                N* child = n->left ? n->left : n->right;
                delete n;
                return child;
            }
            N* s = n->right;                                       // 2 children: in-order successor
            while (s->left != nullptr) s = s->left;
            n->data = s->data;
            bool dummy = false;
            n->right = removeRec(n->right, s->data.id, dummy);
        }
        return rebalance(n);
    }

    void inorder(N* n, T* out, int& idx) const {
        if (n == nullptr) return;
        inorder(n->left, out, idx);
        out[idx++] = n->data;
        inorder(n->right, out, idx);
    }
    template <typename F>
    void walk(N* n, F& f) const {
        if (n == nullptr) return;
        walk(n->left, f);
        f(n->data);
        walk(n->right, f);
    }
    void destroy(N* n) { if (n) { destroy(n->left); destroy(n->right); delete n; } }

public:
    AVLTree() : root(nullptr), count(0) {}
    ~AVLTree() { destroy(root); }

    int size() const { return count; }
    int height() const { return h(root); }

    bool insert(const T& v) {
        bool added = false;
        root = insertRec(root, v, added);
        if (added) count++;
        return added;
    }
    bool remove(int id) {
        bool removed = false;
        root = removeRec(root, id, removed);
        if (removed) count--;
        return removed;
    }
    T* find(int id) {
        N* n = root;
        while (n != nullptr) {
            if (id == n->data.id) return &n->data;
            n = (id < n->data.id) ? n->left : n->right;
        }
        return nullptr;
    }
    // copies all records, ascending by id, into out[] (must hold size() items)
    void toArray(T* out) const { int idx = 0; inorder(root, out, idx); }

    template <typename F>
    void forEach(F f) const { walk(root, f); }
};
