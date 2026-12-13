#pragma once

template<class T>
class LinkedList {
public:
    struct Node {
        T value;
        Node* prev;
        Node* next;
    };

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    Node* cursor_ = nullptr;

public:
    LinkedList() = default;
    ~LinkedList() { clear(); }
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    Node* first() { return head_; }
    const Node* head() const { return head_; }
    const Node* tail() const { return tail_; }
    const Node* current() const { return cursor_; }

    Node* pushBack(const T& value) {
        Node* node = new Node{value, tail_, nullptr};
        if (tail_) tail_->next = node;
        else head_ = node;
        tail_ = node;
        return node;
    }

    void remove(Node* node) {
        if (!node) return;
        if (node->prev) node->prev->next = node->next;
        else head_ = node->next;
        if (node->next) node->next->prev = node->prev;
        else tail_ = node->prev;
        if (cursor_ == node) cursor_ = node->prev ? node->prev : node->next;
        delete node;
    }

    void visit(const T& value) {
        Node* node = new Node{value, cursor_, nullptr};
        while (tail_ && tail_ != cursor_) remove(tail_);
        if (cursor_) cursor_->next = node;
        else head_ = node;
        tail_ = cursor_ = node;
    }

    const Node* back() {
        if (!cursor_ || !cursor_->prev) return nullptr;
        return cursor_ = cursor_->prev;
    }

    const Node* forward() {
        if (!cursor_ || !cursor_->next) return nullptr;
        return cursor_ = cursor_->next;
    }

    void clear() { while (head_) remove(head_); }
};
