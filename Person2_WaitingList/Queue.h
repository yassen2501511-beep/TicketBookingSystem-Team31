#ifndef QUEUE_H
#define QUEUE_H

#include <iostream>
#include "DynamicArray.h"

// ---------------------------------------------------------------
// Queue<T>: manually implemented FIFO queue using a singly linked
// list with a head pointer (front) and a tail pointer (back).
//
//   head -> [A] -> [B] -> [C] -> nullptr
//                          ^ tail
//
// enqueue adds at the tail, dequeue removes from the head,
// so both are O(1) and the first one in is the first one out.
// ---------------------------------------------------------------
template <typename T>
class Queue {
private:
    struct Node {
        T value;
        Node* next;
        explicit Node(const T& v) : value(v), next(nullptr) {}
    };

    Node* head;  // front of the queue (next to leave)
    Node* tail;  // back of the queue (last to arrive)
    int count;

public:
    Queue() : head(nullptr), tail(nullptr), count(0) {}

    // A queue owns its nodes, so copying is disabled (avoids double delete).
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    ~Queue() { clear(); }

    // ENQUEUE: add a value at the back. O(1)
    void enqueue(const T& value) {
        Node* node = new Node(value);
        if (tail == nullptr) {       // queue was empty
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        ++count;
    }

    // DEQUEUE: remove the value at the front and give it back in "out".
    // Returns false if the queue is empty. O(1)
    bool dequeue(T& out) {
        if (head == nullptr) return false;
        Node* old = head;
        out = old->value;
        head = head->next;
        if (head == nullptr) tail = nullptr;  // queue became empty
        delete old;
        --count;
        return true;
    }

    // FRONT: look at the first value without removing it. O(1)
    bool front(T& out) const {
        if (head == nullptr) return false;
        out = head->value;
        return true;
    }

    bool isEmpty() const { return head == nullptr; }
    int size() const { return count; }

    // Linear search. O(n)
    bool contains(const T& value) const {
        for (Node* cur = head; cur != nullptr; cur = cur->next) {
            if (cur->value == value) return true;
        }
        return false;
    }

    // Remove a value from the MIDDLE of the queue (used when a waiting
    // customer cancels their request). Order of the others is unchanged. O(n)
    bool remove(const T& value) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur != nullptr) {
            if (cur->value == value) {
                if (prev == nullptr) head = cur->next;   // removing the head
                else prev->next = cur->next;
                if (cur == tail) tail = prev;            // removing the tail
                delete cur;
                --count;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    // Copy all values in FIFO order into a DynamicArray (used by the GUI). O(n)
    void toArray(DynamicArray<T>& out) const {
        for (Node* cur = head; cur != nullptr; cur = cur->next) out.add(cur->value);
    }

    // DISPLAY: print the queue from front to back (console). O(n)
    void display() const {
        std::cout << "[front] ";
        for (Node* cur = head; cur != nullptr; cur = cur->next) {
            std::cout << cur->value;
            if (cur->next != nullptr) std::cout << " -> ";
        }
        std::cout << " [back]" << std::endl;
    }

    void clear() {
        T dummy;
        while (dequeue(dummy)) {}
    }
};

#endif // QUEUE_H
