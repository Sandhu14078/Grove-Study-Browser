#pragma once

// Comparator returns a negative number, zero, or a positive number.
template<class T, class Compare, bool Balanced = false>
class BST {
    struct Node {
        T value;
        Node* left = nullptr;
        Node* right = nullptr;
        int height = 1;
    };
    Node* root_ = nullptr;
    Compare compare_{};

    static int height(const Node* node) { return node ? node->height : 0; }
    static int balance(const Node* node) { return height(node->left) - height(node->right); }

    static void update(Node* node) {
        const int left = height(node->left);
        const int right = height(node->right);
        node->height = 1 + (left > right ? left : right);
    }

    static Node* rotateRight(Node* root) {
        Node* pivot = root->left;
        root->left = pivot->right;
        pivot->right = root;
        update(root);
        update(pivot);
        return pivot;
    }

    static Node* rotateLeft(Node* root) {
        Node* pivot = root->right;
        root->right = pivot->left;
        pivot->left = root;
        update(root);
        update(pivot);
        return pivot;
    }

    static Node* restore(Node* node) {
        update(node);
        if constexpr (Balanced) {
            if (balance(node) > 1) {
                if (balance(node->left) < 0) node->left = rotateLeft(node->left);
                return rotateRight(node);
            }
            if (balance(node) < -1) {
                if (balance(node->right) > 0) node->right = rotateRight(node->right);
                return rotateLeft(node);
            }
        }
        return node;
    }

    Node* insert(Node* node, const T& value) {
        if (!node) return new Node{value};
        const int order = compare_(value, node->value);
        if (order < 0) node->left = insert(node->left, value);
        if (order > 0) node->right = insert(node->right, value);
        return restore(node);
    }

    Node* erase(Node* node, const T& value) {
        if (!node) return nullptr;
        const int order = compare_(value, node->value);
        if (order < 0) node->left = erase(node->left, value);
        else if (order > 0) node->right = erase(node->right, value);
        else {
            if (!node->left || !node->right) {
                Node* child = node->left ? node->left : node->right;
                delete node;
                return child;
            }
            Node* successor = node->right;
            while (successor->left) successor = successor->left;
            const T replacement = successor->value;
            node->value = replacement;
            node->right = erase(node->right, replacement);
        }
        return restore(node);
    }

    static void destroy(Node* node) {
        if (!node) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    template<class Position, class Visitor>
    static void range(const Node* node, const Position& position, Visitor& visit) {
        if (!node) return;
        const int order = position(node->value);
        if (order >= 0) range(node->left, position, visit);
        if (order == 0) visit(node->value);
        if (order <= 0) range(node->right, position, visit);
    }

    bool valid(const Node* node, const T* low, const T* high) const {
        if (!node) return true;
        if ((low && compare_(*low, node->value) >= 0) ||
            (high && compare_(node->value, *high) >= 0)) return false;
        const int left = height(node->left);
        const int right = height(node->right);
        if (node->height != 1 + (left > right ? left : right)) return false;
        if constexpr (Balanced) {
            if (left - right > 1 || right - left > 1) return false;
        }
        return valid(node->left, low, &node->value) && valid(node->right, &node->value, high);
    }

public:
    // Read-only access for walking the actual child links in the visualizer.
    const Node* root() const { return root_; }
    BST() = default;
    ~BST() { destroy(root_); }
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    void insert(const T& value) { root_ = insert(root_, value); }
    void erase(const T& value) { root_ = erase(root_, value); }
    int height() const { return height(root_); }
    bool valid() const { return valid(root_, nullptr, nullptr); }

    const T* find(const T& value) const {
        const Node* node = root_;
        while (node) {
            const int order = compare_(value, node->value);
            if (order == 0) return &node->value;
            node = order < 0 ? node->left : node->right;
        }
        return nullptr;
    }

    // Position returns -1 below the interval, 0 inside and +1 above.
    template<class Position, class Visitor>
    void range(Position position, Visitor visitor) const { range(root_, position, visitor); }
};
