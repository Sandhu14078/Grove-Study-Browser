#pragma once
#include "DynamicArray.h"

template<class T, class Compare, bool Maximum>
class BinaryHeap {
    DynamicArray<T> data_;
    Compare compare_{};

    bool ahead(const T& a, const T& b) const {
        const int order = compare_(a, b);
        return Maximum ? order > 0 : order < 0;
    }

    void swap(int a, int b) {
        const T saved = data_[a];
        data_[a] = data_[b];
        data_[b] = saved;
    }

public:
    const T& at(int i) const { return data_[i]; }
    int size() const { return data_.size(); }
    const T* peek() const { return data_.empty() ? nullptr : &data_[0]; }

    void push(const T& value) {
        data_.push(value);
        int i = size() - 1;
        while (i > 0) {
            const int parent = (i - 1) / 2;
            if (!ahead(data_[i], data_[parent])) break;
            swap(i, parent);
            i = parent;
        }
    }

    bool extract(T& value) {
        if (data_.empty()) return false;
        value = data_[0];
        data_[0] = data_[size() - 1];
        data_.pop();
        int i = 0;
        while (2 * i + 1 < size()) {
            int child = 2 * i + 1;
            if (child + 1 < size() && ahead(data_[child + 1], data_[child])) ++child;
            if (!ahead(data_[child], data_[i])) break;
            swap(i, child);
            i = child;
        }
        return true;
    }

    bool valid() const {
        for (int i = 1; i < size(); ++i)
            if (ahead(data_[i], data_[(i - 1) / 2])) return false;
        return true;
    }
};

template<class T, class Compare>
using MaxHeap = BinaryHeap<T, Compare, true>;

template<class T, class Compare>
using MinHeap = BinaryHeap<T, Compare, false>;
