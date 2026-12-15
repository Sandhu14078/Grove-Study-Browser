#pragma once
#include "HashTable.h"

// A result uses card. A spelling suggestion uses word instead.
struct HeapEntry {
    const Item* card = nullptr;
    Entry* word = nullptr;
    double priority = 0;
};

class Heap {
public:
    HeapEntry data[MaxWords];
    int count = 0;
    bool smallestFirst = false;

    bool ahead(HeapEntry a, HeapEntry b) {
        if (a.priority != b.priority) {
            if (smallestFirst) return a.priority < b.priority;
            return a.priority > b.priority;
        }
        if (a.word != nullptr) {
            if (a.word->count != b.word->count) return a.word->count > b.word->count;
            return strcmp(a.word->word, b.word->word) < 0;
        }
        return a.card->id < b.card->id;
    }

    void exchange(int i, int j) {
        HeapEntry temp = data[i];
        data[i] = data[j];
        data[j] = temp;
    }

    void push(HeapEntry value) {
        int i = count;
        data[i] = value;
        count++;
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (!ahead(data[i], data[parent])) break;
            exchange(i, parent);
            i = parent;
        }
    }

    // Call only while count is positive.
    HeapEntry extract() {
        HeapEntry first = data[0];
        count--;
        data[0] = data[count];
        int i = 0;
        while (2 * i + 1 < count) {
            int child = 2 * i + 1;
            int right = child + 1;
            if (right < count && ahead(data[right], data[child])) child = right;
            if (!ahead(data[child], data[i])) break;
            exchange(i, child);
            i = child;
        }
        return first;
    }
};
