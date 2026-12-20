#ifndef DYNAMICARRAY_H
#define DYNAMICARRAY_H

#include <stdexcept>


template <typename T>
class DynamicArray {
private:
    T* data;       // pointer to our array
    int length;    // how many elements are really stored
    int capacity;  // maximum number of elements the array can hold

    //resizing creates a new array and copies the elements before deleting old array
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

    // assignment operator overloading (deep copy)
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

    // Destructor
    ~DynamicArray() { delete[] data; }

    // inserts at the end [Amortized O(1)]
    void add(const T& value) {
        if (length == capacity) resize(capacity * 2);
        data[length++] = value;
    }

    // inserts at a given index [O(n) because elements must shift right]
    bool insertAt(int index, const T& value) {
        if (index < 0 || index > length) return false;
        if (length == capacity) resize(capacity * 2);
        for (int i = length; i > index; --i) data[i] = data[i - 1];
        data[index] = value;
        ++length;
        return true;
    }

    // removes the element at a given index [O(n) because elements shift left]
    bool removeAt(int index) {
        if (index < 0 || index >= length) return false;
        for (int i = index; i < length - 1; ++i) data[i] = data[i + 1];
        --length;
        return true;
    }

    // linear search which returns index or -1 [O(n)]
    int indexOf(const T& value) const {
        for (int i = 0; i < length; ++i) {
            if (data[i] == value) return i;
        }
        return -1;
    }

    bool contains(const T& value) const { 
        return indexOf(value) != -1; 
    }

    // to access elements by index [O(1)]
    T& at(int index) {
        if (index < 0 || index >= length) throw std::out_of_range("DynamicArray index out of range");
        return data[index];
    }

    const T& at(int index) const {
        if (index < 0 || index >= length) throw std::out_of_range("DynamicArray index out of range");
        return data[index];
    }

    T& operator[](int index) { 
        return at(index); 
    }

    const T& operator[](int index) const { 
        return at(index); 
    }

    int size() const { return length; }
    int getCapacity() const { return capacity; }
    bool isEmpty() const { return length == 0; }
    void clear() { length = 0; }
};

#endif 


