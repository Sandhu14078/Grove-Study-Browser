#pragma once
#include "LinkedList.h"
#include <cstring>

inline constexpr int WordCapacity = 128;

template<class T>
class HashTable {
    struct Entry {
        char key[WordCapacity];
        T value;
    };
    using Bucket = LinkedList<Entry*>;
    int capacity_ = 16;
    int size_ = 0;
    Bucket* buckets_ = new Bucket[capacity_];

    static unsigned index(const char* key, int capacity) {
        unsigned hash = 0;
        while (*key) hash = hash * 31u + static_cast<unsigned char>(*key++);
        return hash % static_cast<unsigned>(capacity);
    }

    Entry* entry(const char* key) const {
        const auto* node = buckets_[index(key, capacity_)].head();
        while (node) {
            if (std::strcmp(node->value->key, key) == 0) return node->value;
            node = node->next;
        }
        return nullptr;
    }

    void rehash() {
        const int expanded = capacity_ * 2;
        Bucket* replacement = new Bucket[expanded];
        try {
            for (int i = 0; i < capacity_; ++i) {
                for (auto* node = buckets_[i].head(); node; node = node->next) {
                    Entry* value = node->value;
                    replacement[index(value->key, expanded)].pushBack(value);
                }
            }
        } catch (...) {
            delete[] replacement;
            throw;
        }
        delete[] buckets_;
        buckets_ = replacement;
        capacity_ = expanded;
    }

public:
    HashTable() = default;
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    ~HashTable() {
        for (int i = 0; i < capacity_; ++i)
            for (auto* node = buckets_[i].head(); node; node = node->next) delete node->value;
        delete[] buckets_;
    }

    int size() const { return size_; }
    unsigned bucketFor(const char* key) const { return index(key, capacity_); }
    int bucketCount() const { return capacity_; }

    T* find(const char* key) {
        Entry* found = entry(key);
        return found ? &found->value : nullptr;
    }
    const T* find(const char* key) const {
        const Entry* found = entry(key);
        return found ? &found->value : nullptr;
    }

    T* ensure(const char* key) {
        if (T* found = find(key)) return found;
        if (std::strlen(key) >= WordCapacity) return nullptr;
        if ((size_ + 1) * 4 > capacity_ * 3) rehash();
        Entry* created = new Entry{};
        std::strcpy(created->key, key);
        try {
            buckets_[index(key, capacity_)].pushBack(created);
        } catch (...) {
            delete created;
            throw;
        }
        ++size_;
        return &created->value;
    }

    bool erase(const char* key) {
        Bucket& bucket = buckets_[index(key, capacity_)];
        // The mutable chain is needed only when the requested entry is found.
        for (auto* node = bucket.first(); node; node = node->next) {
            if (std::strcmp(node->value->key, key) != 0) continue;
            delete node->value;
            bucket.remove(node);
            --size_;
            return true;
        }
        return false;
    }

    template<class Visitor>
    void each(Visitor visit) const {
        for (int i = 0; i < capacity_; ++i)
            for (auto* node = buckets_[i].head(); node; node = node->next)
                visit(static_cast<const char*>(node->value->key),
                      static_cast<const T&>(node->value->value));
    }
};
