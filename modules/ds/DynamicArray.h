#pragma once

template<class T>
class DynamicArray {
    T* data_ = nullptr;
    int size_ = 0;
    int capacity_ = 0;

public:
    DynamicArray() = default;
    ~DynamicArray() { delete[] data_; }
    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;

    int capacity() const { return capacity_; }
    int size() const { return size_; }
    bool empty() const { return size_ == 0; }
    T& operator[](int i) { return data_[i]; }
    const T& operator[](int i) const { return data_[i]; }

    void push(T value) {
        if (size_ == capacity_) {
            const int capacity = capacity_ == 0 ? 8 : capacity_ * 2;
            T* replacement = new T[capacity]{};
            for (int i = 0; i < size_; ++i) replacement[i] = data_[i];
            delete[] data_;
            data_ = replacement;
            capacity_ = capacity;
        }
        data_[size_++] = value;
    }

    void pop() { if (size_ > 0) --size_; }
    void clear() { size_ = 0; }
};
