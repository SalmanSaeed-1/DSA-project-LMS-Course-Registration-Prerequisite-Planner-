#ifndef HASH_MAP_H
#define HASH_MAP_H

// Hash map with separate chaining.
// There was no hash map in the class files, so this one is written in the
// same style as the linked lists: the table is an array of buckets, and each
// bucket is the head of a singly linked chain of (key, value) nodes. Keys that
// hash to the same bucket are simply added to that bucket's chain.
//
// Used for: students by registration number, users by username, courses by
// code, and course code -> vertex number in the prerequisite graph.
//
// Complexity: insert / find / remove O(1) on average, O(n) in the worst case.
// When the load factor (entries / buckets) goes above 0.75 the table doubles
// and every node is moved to its new bucket (rehashing), so chains stay short.

#include <string>

// djb2 string hash: hash = hash * 33 + c for every character.
inline unsigned long hashOf(const std::string& key) {
    unsigned long hash = 5381;
    for (char c : key) {
        hash = hash * 33 + static_cast<unsigned char>(c);
    }
    return hash;
}

inline unsigned long hashOf(int key) {
    return static_cast<unsigned long>(key);
}

template <typename K, typename V>
class HashMap {
public:
    struct Node {
        K key;
        V value;
        Node* next;
    };

private:
    Node** buckets;   // array of chain heads
    int numBuckets;
    int count;        // number of (key, value) pairs stored

    int bucketIndex(const K& key, int bucketTotal) const {
        return static_cast<int>(hashOf(key) % static_cast<unsigned long>(bucketTotal));
    }

    // Move every node into a new, larger bucket array. O(n)
    void rehash(int newBucketCount) {
        Node** newBuckets = new Node*[newBucketCount];
        for (int i = 0; i < newBucketCount; i++) {
            newBuckets[i] = nullptr;
        }

        for (int i = 0; i < numBuckets; i++) {
            Node* current = buckets[i];
            while (current != nullptr) {
                Node* next = current->next;
                int index = bucketIndex(current->key, newBucketCount);
                current->next = newBuckets[index];   // insert at head of new chain
                newBuckets[index] = current;
                current = next;
            }
        }

        delete[] buckets;
        buckets = newBuckets;
        numBuckets = newBucketCount;
    }

public:
    explicit HashMap(int initialBuckets = 16)
        : buckets(nullptr), numBuckets(initialBuckets < 1 ? 1 : initialBuckets), count(0) {
        buckets = new Node*[numBuckets];
        for (int i = 0; i < numBuckets; i++) {
            buckets[i] = nullptr;
        }
    }

    ~HashMap() {
        clear();
        delete[] buckets;
    }

    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    // Add a new key, or update the value if the key is already there.
    // Returns true if the key was new.
    bool insert(const K& key, const V& value) {
        int index = bucketIndex(key, numBuckets);
        for (Node* current = buckets[index]; current != nullptr; current = current->next) {
            if (current->key == key) {
                current->value = value;
                return false;
            }
        }

        buckets[index] = new Node{key, value, buckets[index]};
        count++;

        if (count * 4 > numBuckets * 3) {   // load factor > 0.75
            rehash(numBuckets * 2);
        }
        return true;
    }

    // Pointer to the value stored for key, or nullptr if the key is missing.
    V* find(const K& key) {
        int index = bucketIndex(key, numBuckets);
        for (Node* current = buckets[index]; current != nullptr; current = current->next) {
            if (current->key == key) {
                return &current->value;
            }
        }
        return nullptr;
    }

    const V* find(const K& key) const {
        int index = bucketIndex(key, numBuckets);
        for (Node* current = buckets[index]; current != nullptr; current = current->next) {
            if (current->key == key) {
                return &current->value;
            }
        }
        return nullptr;
    }

    bool contains(const K& key) const { return find(key) != nullptr; }

    // Remove key from its chain. Returns false if the key is missing.
    bool remove(const K& key) {
        int index = bucketIndex(key, numBuckets);
        Node* previous = nullptr;
        Node* current = buckets[index];
        while (current != nullptr && !(current->key == key)) {
            previous = current;
            current = current->next;
        }
        if (current == nullptr) {
            return false;
        }

        if (previous == nullptr) {
            buckets[index] = current->next;
        } else {
            previous->next = current->next;
        }
        delete current;
        count--;
        return true;
    }

    // Delete every entry (the bucket array is kept).
    void clear() {
        for (int i = 0; i < numBuckets; i++) {
            Node* current = buckets[i];
            while (current != nullptr) {
                Node* next = current->next;
                delete current;
                current = next;
            }
            buckets[i] = nullptr;
        }
        count = 0;
    }

    // Call visit(key, value) for every entry, bucket by bucket.
    // Example: map.forEach([](const std::string& k, Student* s) { ... });
    template <typename Visitor>
    void forEach(Visitor visit) const {
        for (int i = 0; i < numBuckets; i++) {
            for (Node* current = buckets[i]; current != nullptr; current = current->next) {
                visit(current->key, current->value);
            }
        }
    }

    // Length of the longest chain (how well the keys are spread).
    int longestChain() const {
        int longest = 0;
        for (int i = 0; i < numBuckets; i++) {
            int length = 0;
            for (Node* current = buckets[i]; current != nullptr; current = current->next) {
                length++;
            }
            if (length > longest) {
                longest = length;
            }
        }
        return longest;
    }

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
    int bucketCount() const { return numBuckets; }
    Node* getBucket(int index) const { return buckets[index]; }
};

#endif // HASH_MAP_H
