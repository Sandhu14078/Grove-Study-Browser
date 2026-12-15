#pragma once
#include "../engine/Item.h"

// One word can point to many card positions.
struct Entry {
    char word[WordCapacity];
    int slots[MaxCards];
    int count = 0;
    Entry* next = nullptr;
};

const int Buckets = 257;

class HashTable {
public:
    Entry* bucket[Buckets] = {};
    int wordCount = 0;

    int hash(const char key[]) {
        int answer = 0;
        for (int i = 0; key[i]; i++) {
            answer = (answer * 31 + key[i]) % Buckets;
        }
        return answer;
    }

    Entry* find(const char key[]) {
        int b = hash(key);
        Entry* node = bucket[b];
        while (node != nullptr) {
            if (strcmp(node->word, key) == 0) return node;
            node = node->next;
        }
        return nullptr;
    }

    bool insert(const char key[], int slot) {
        Entry* node = find(key);
        if (node == nullptr) {
            if (wordCount == MaxWords) return false;
            int b = hash(key);
            node = new Entry;
            strcpy(node->word, key);
            node->next = bucket[b];
            bucket[b] = node;
            wordCount++;
        }
        // Cards arrive in order. Repeating the same tag adds no extra match.
        if (node->count == 0 || node->slots[node->count - 1] != slot) {
            node->slots[node->count] = slot;
            node->count++;
        }
        return true;
    }

    ~HashTable() {
        for (int i = 0; i < Buckets; i++) {
            while (bucket[i] != nullptr) {
                Entry* old = bucket[i];
                bucket[i] = old->next;
                delete old;
            }
        }
    }
};
