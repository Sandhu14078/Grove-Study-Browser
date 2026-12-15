#pragma once
#include "BST.h"

class AVLTree {
public:
    TreeNode* root = nullptr;

    int balance(TreeNode* node) {
        return height(node->left) - height(node->right);
    }

    TreeNode* rotateRight(TreeNode* top) {
        TreeNode* pivot = top->left;
        top->left = pivot->right;
        pivot->right = top;
        updateHeight(top);
        updateHeight(pivot);
        return pivot;
    }

    TreeNode* rotateLeft(TreeNode* top) {
        TreeNode* pivot = top->right;
        top->right = pivot->left;
        pivot->left = top;
        updateHeight(top);
        updateHeight(pivot);
        return pivot;
    }

    TreeNode* insert(TreeNode* node, const Item* card) {
        if (node == nullptr) {
            node = new TreeNode;
            node->card = card;
            return node;
        }

        int order = card->minutes - node->card->minutes;
        if (order == 0) order = card->id - node->card->id;
        if (order < 0) node->left = insert(node->left, card);
        if (order > 0) node->right = insert(node->right, card);
        updateHeight(node);

        // A zigzag needs one extra rotation on the child first.
        if (balance(node) > 1) {
            if (balance(node->left) < 0) node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (balance(node) < -1) {
            if (balance(node->right) > 0) node->right = rotateRight(node->right);
            return rotateLeft(node);
        }
        return node;
    }

    void range(TreeNode* node, int low, int high, Results& out) {
        if (node == nullptr) return;
        int time = node->card->minutes;
        if (time >= low) range(node->left, low, high, out);
        if (time >= low && time <= high) out.add(node->card, time);
        if (time <= high) range(node->right, low, high, out);
    }

    ~AVLTree() {
        destroy(root);
    }
};
