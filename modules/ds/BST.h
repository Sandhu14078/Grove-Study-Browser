#pragma once
#include "../engine/Item.h"

// Both trees store links to cards owned by the engine.
struct TreeNode {
    const Item* card;
    TreeNode* left = nullptr;
    TreeNode* right = nullptr;
    int height = 1;
};

inline int height(TreeNode* node) {
    if (node == nullptr) return 0;
    return node->height;
}

inline void updateHeight(TreeNode* node) {
    int a = height(node->left);
    int b = height(node->right);
    if (a > b) node->height = a + 1;
    else node->height = b + 1;
}

inline void destroy(TreeNode* node) {
    if (node == nullptr) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

class BST {
public:
    TreeNode* root = nullptr;

    TreeNode* insert(TreeNode* node, const Item* card) {
        if (node == nullptr) {
            node = new TreeNode;
            node->card = card;
            return node;
        }
        int order = alphabetical(card->title, node->card->title);
        if (order == 0) order = card->id - node->card->id;
        if (order < 0) node->left = insert(node->left, card);
        if (order > 0) node->right = insert(node->right, card);
        updateHeight(node);
        return node;
    }

    // Visit in alphabetical order. Skip branches outside the prefix.
    void browse(TreeNode* node, const char prefix[], Results& out) {
        if (node == nullptr) return;
        int order = alphabetical(node->card->title, prefix, true);
        if (order >= 0) browse(node->left, prefix, out);
        if (order == 0) out.add(node->card, 0);
        if (order <= 0) browse(node->right, prefix, out);
    }

    ~BST() {
        destroy(root);
    }
};
