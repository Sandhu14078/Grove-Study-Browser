#pragma once
#include "../engine/Item.h"

struct HistoryNode {
    Query value;
    HistoryNode* prev;
    HistoryNode* next;
};

class LinkedList {
public:
    HistoryNode* head = nullptr;
    HistoryNode* tail = nullptr;
    HistoryNode* current = nullptr;

    // Search after Back discards only the forward branch.
    void visit(Query query) {
        while (tail != current) {
            HistoryNode* old = tail;
            tail = tail->prev;
            delete old;
        }
        HistoryNode* node = new HistoryNode;
        node->value = query;
        node->prev = tail;
        node->next = nullptr;
        if (tail == nullptr) head = node;
        else tail->next = node;
        tail = node;
        current = node;
    }

    bool back(Query& answer) {
        if (current == nullptr || current->prev == nullptr) return false;
        current = current->prev;
        answer = current->value;
        return true;
    }

    bool forward(Query& answer) {
        if (current == nullptr || current->next == nullptr) return false;
        current = current->next;
        answer = current->value;
        return true;
    }

    void clear() {
        while (head != nullptr) {
            HistoryNode* old = head;
            head = head->next;
            delete old;
        }
        tail = nullptr;
        current = nullptr;
    }

    ~LinkedList() {
        clear();
    }
};
