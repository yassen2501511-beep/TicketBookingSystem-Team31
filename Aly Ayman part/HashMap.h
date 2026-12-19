#ifndef HASHMAP_H
#define HASHMAP_H

#include <string>
#include "DynamicArray.h"

// ---------------------------------------------------------------
// HashMap<V>: manually implemented hash table with string keys.
//
// COLLISION HANDLING: separate chaining.
// The table is an array of "buckets"; each bucket is a linked list
// of nodes. If two keys hash to the same bucket, they simply sit in
// the same list.
//
//   bucket 0: nullptr
//   bucket 1: [key A] -> [key B]     (A and B collided)
//   bucket 2: [key C]
//
// When the table gets too full (load factor > 0.75) it doubles in
// size and every node is moved to its new bucket ("rehashing").
// ---------------------------------------------------------------
template <typename V>
class HashMap {
private:
    struct Node {
        std::string key;
        V value;
        Node* next;
        Node(const std::string& k, const V& v) : key(k), value(v), next(nullptr) {}
    };

    Node** buckets;   // array of linked-list heads
    int bucketCount;
    int count;        // number of stored key/value pairs

    // Hash function: polynomial rolling hash (h = h*31 + c).
    int hashFunction(const std::string& key, int tableSize) const {
        unsigned long h = 0;
        for (std::size_t i = 0; i < key.size(); ++i) {
            h = h * 31 + static_cast<unsigned char>(key[i]);
        }
        return static_cast<int>(h % tableSize);
    }

    Node* findNode(const std::string& key) const {
        int index = hashFunction(key, bucketCount);
        for (Node* cur = buckets[index]; cur != nullptr; cur = cur->next) {
            if (cur->key == key) return cur;
        }
        return nullptr;
    }

    // Double the table size and re-link every node. Nodes are NOT copied,
    // only re-linked, so pointers to values stay valid.
    void rehash() {
        int newCount = bucketCount * 2;
        Node** newBuckets = new Node*[newCount];
        for (int i = 0; i < newCount; ++i) newBuckets[i] = nullptr;

        for (int i = 0; i < bucketCount; ++i) {
            Node* cur = buckets[i];
            while (cur != nullptr) {
                Node* next = cur->next;
                int idx = hashFunction(cur->key, newCount);
                cur->next = newBuckets[idx];   // insert at head of new bucket
                newBuckets[idx] = cur;
                cur = next;
            }
        }
        delete[] buckets;
        buckets = newBuckets;
        bucketCount = newCount;
    }

public:
    explicit HashMap(int initialBuckets = 16)
        : buckets(nullptr), bucketCount(initialBuckets > 0 ? initialBuckets : 16), count(0) {
        buckets = new Node*[bucketCount];
        for (int i = 0; i < bucketCount; ++i) buckets[i] = nullptr;
    }

    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    ~HashMap() {
        for (int i = 0; i < bucketCount; ++i) {
            Node* cur = buckets[i];
            while (cur != nullptr) {
                Node* next = cur->next;
                delete cur;
                cur = next;
            }
        }
        delete[] buckets;
    }

    // INSERTION. Returns false if the key already exists. Average O(1).
    bool insert(const std::string& key, const V& value) {
        if (findNode(key) != nullptr) return false;
        if (count + 1 > bucketCount * 3 / 4) rehash();   // keep load factor low
        int index = hashFunction(key, bucketCount);
        Node* node = new Node(key, value);
        node->next = buckets[index];   // put new node at the head of the chain
        buckets[index] = node;
        ++count;
        return true;
    }

    // SEARCHING. Returns a pointer to the stored value, or nullptr. Average O(1).
    // Because it is a pointer, the caller can also modify the value in place.
    V* get(const std::string& key) {
        Node* node = findNode(key);
        return node ? &node->value : nullptr;
    }

    bool contains(const std::string& key) const { return findNode(key) != nullptr; }

    // UPDATING: replace the value of an existing key. Average O(1).
    bool update(const std::string& key, const V& newValue) {
        Node* node = findNode(key);
        if (node == nullptr) return false;
        node->value = newValue;
        return true;
    }

    // DELETION: remove a key. Average O(1).
    bool remove(const std::string& key) {
        int index = hashFunction(key, bucketCount);
        Node* prev = nullptr;
        Node* cur = buckets[index];
        while (cur != nullptr) {
            if (cur->key == key) {
                if (prev == nullptr) buckets[index] = cur->next;
                else prev->next = cur->next;
                delete cur;
                --count;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }

    // Collect pointers to ALL stored values (used for scans). O(n + buckets)
    void collectValues(DynamicArray<V*>& out) {
        for (int i = 0; i < bucketCount; ++i) {
            for (Node* cur = buckets[i]; cur != nullptr; cur = cur->next) {
                out.add(&cur->value);
            }
        }
    }
};

#endif // HASHMAP_H
