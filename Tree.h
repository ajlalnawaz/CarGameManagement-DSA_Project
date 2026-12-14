#pragma once
// ============================================================================
//  Tree.h  -  ScoreTree: an AVL tree of score entries ordered by time
//
//  It is a self-balancing binary search tree: after every insert the tree
//  rotates so the heights of the two children of any node differ by at most 1.
//  That guarantees the height stays O(log n), even if scores arrive already
//  sorted (where a plain BST would degrade into a linked list).
//
//     insert                 : O(log n) guaranteed
//     rankOf (order-statistic): O(log n)  - every node stores its subtree size
//     in-order traversal     : O(n)       - gives the scores in ascending order
//
//  Equal times are all kept (duplicates).  Rotations may move an equal time to
//  either side of its twin, but "left <= node <= right" always holds, so the
//  ordering and rank queries stay correct.
// ============================================================================
#include "Sorting.h"

struct TreeNode {
    ScoreEntry data;
    TreeNode* left;
    TreeNode* right;
    int height;             // AVL balance information
    int size;               // number of nodes in the subtree rooted here

    TreeNode(const ScoreEntry& e) : data(e), left(nullptr), right(nullptr), height(1), size(1) {}
};

class ScoreTree {
private:
    TreeNode* root;
    ScoreTree(const ScoreTree&);
    ScoreTree& operator=(const ScoreTree&);

    static int sizeOf(TreeNode* n) { return n ? n->size : 0; }
    static int heightOf(TreeNode* n) { return n ? n->height : 0; }

    static void update(TreeNode* n) {
        int l = heightOf(n->left), r = heightOf(n->right);
        n->height = 1 + (l > r ? l : r);
        n->size = 1 + sizeOf(n->left) + sizeOf(n->right);
    }

    static TreeNode* rotateRight(TreeNode* y) {
        TreeNode* x = y->left;
        y->left = x->right;
        x->right = y;
        update(y); update(x);               // lower node first
        return x;
    }
    static TreeNode* rotateLeft(TreeNode* x) {
        TreeNode* y = x->right;
        x->right = y->left;
        y->left = x;
        update(x); update(y);
        return y;
    }
    static TreeNode* rebalance(TreeNode* n) {
        update(n);
        int bf = heightOf(n->left) - heightOf(n->right);      // balance factor
        if (bf > 1) {                                         // left heavy
            if (heightOf(n->left->left) < heightOf(n->left->right)) n->left = rotateLeft(n->left);     // left-right
            return rotateRight(n);
        }
        if (bf < -1) {                                        // right heavy
            if (heightOf(n->right->right) < heightOf(n->right->left)) n->right = rotateRight(n->right); // right-left
            return rotateLeft(n);
        }
        return n;
    }

    TreeNode* insertRec(TreeNode* node, const ScoreEntry& e) {
        if (node == nullptr) return new TreeNode(e);                  // base case
        if (e.time < node->data.time) node->left = insertRec(node->left, e);
        else                          node->right = insertRec(node->right, e);   // ties go right
        return rebalance(node);                                       // fix balance on the way back up
    }

    void inorderRec(TreeNode* node, ScoreEntry* out, int& idx) const {
        if (node == nullptr) return;
        inorderRec(node->left, out, idx);       // 1) everything faster
        out[idx++] = node->data;                // 2) this node
        inorderRec(node->right, out, idx);      // 3) everything slower
    }

    int countLessRec(TreeNode* node, double t) const {
        if (node == nullptr) return 0;
        if (t <= node->data.time) return countLessRec(node->left, t);
        return 1 + sizeOf(node->left) + countLessRec(node->right, t);
    }

    void destroyRec(TreeNode* node) {
        if (node == nullptr) return;
        destroyRec(node->left);
        destroyRec(node->right);
        delete node;
    }

public:
    ScoreTree() : root(nullptr) {}
    ~ScoreTree() { destroyRec(root); }

    void insert(const ScoreEntry& e) { root = insertRec(root, e); }
    int size() const { return sizeOf(root); }
    int height() const { return heightOf(root); }      // O(1): stored in the root

    // fills out[] (must hold size() items) in ascending time order
    void toSortedArray(ScoreEntry* out) const { int idx = 0; inorderRec(root, out, idx); }

    // 1-based rank of a time: 1 + number of strictly faster times
    int rankOf(double t) const { return countLessRec(root, t) + 1; }
};
