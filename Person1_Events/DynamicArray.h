#ifndef DYNAMICARRAY_H
#define DYNAMICARRAY_H

#include <stdexcept>

// ---------------------------------------------------------------
// DynamicArray<T>: a manually implemented resizable array
// (our own replacement for std::vector).
//
// Idea: keep a normal C++ array "data" with a fixed "capacity".
// When it becomes full, allocate a bigger array (double the size),
// copy all elements, and delete the old one.
// ---------------------------------------------------------------
template <typename T>
class DynamicArray {
private:
    T* data;       // the underlying array
    int length;    // how many elements are really stored
    int capacity;  // how many elements fit before we must resize

    // RESIZING: allocate a new array, copy elements, free the old one.
    void resize(int newCapacity) {
        T* newData = new T[newCapacity];
        for (int i = 0; i < length; ++i) {
            newData[i] = data[i];
        }
        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

public:
    explicit DynamicArray(int initialCapacity = 4)
        : data(nullptr), length(0),
          capacity(initialCapacity > 0 ? initialCapacity : 4) {
        data = new T[capacity];
    }

    // Copy constructor (deep copy)
    DynamicArray(const DynamicArray& other)
        : data(new T[other.capacity]), length(other.length),
          capacity(other.capacity) {
        for (int i = 0; i < length; ++i) data[i] = other.data[i];
    }

    // Copy assignment (deep copy)
    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            T* newData = new T[other.capacity];
            for (int i = 0; i < other.length; ++i) newData[i] = other.data[i];
            delete[] data;
            data = newData;
            length = other.length;
            capacity = other.capacity;
        }
        return *this;
    }

    ~DynamicArray() { delete[] data; }

    // INSERTION at the end. Amortized O(1) (resize is rare).
    void add(const T& value) {
        if (length == capacity) resize(capacity * 2);
        data[length++] = value;
    }

    // INSERTION at a given index. O(n) because elements must shift right.
    bool insertAt(int index, const T& value) {
        if (index < 0 || index > length) return false;
        if (length == capacity) resize(capacity * 2);
        for (int i = length; i > index; --i) data[i] = data[i - 1];
        data[index] = value;
        ++length;
        return true;
    }

    // Remove the element at index. O(n) because elements shift left.
    bool removeAt(int index) {
        if (index < 0 || index >= length) return false;
        for (int i = index; i < length - 1; ++i) data[i] = data[i + 1];
        --length;
        return true;
    }

    // SEARCHING: linear search, returns index or -1. O(n).
    // (T must support operator==)
    int indexOf(const T& value) const {
        for (int i = 0; i < length; ++i) {
            if (data[i] == value) return i;
        }
        return -1;
    }

    bool contains(const T& value) const { return indexOf(value) != -1; }

    // ACCESSING elements by index. O(1).
    T& at(int index) {
        if (index < 0 || index >= length) throw std::out_of_range("DynamicArray index out of range");
        return data[index];
    }
    const T& at(int index) const {
        if (index < 0 || index >= length) throw std::out_of_range("DynamicArray index out of range");
        return data[index];
    }
    T& operator[](int index) { return at(index); }
    const T& operator[](int index) const { return at(index); }

    int size() const { return length; }
    int getCapacity() const { return capacity; }
    bool isEmpty() const { return length == 0; }
    void clear() { length = 0; }
};

#endif // DYNAMICARRAY_H
