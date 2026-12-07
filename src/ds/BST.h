#ifndef BST_H
#define BST_H

// Binary search tree of (key, value) pairs.
// Based on tree-bst-HUAWEI.cpp from class: the same recursive insert,
// findMin, deleteNode and traversals, made into a template that stores a value
// with each key. Traversals write into a SinglyLinkedList instead of cout.
//
// Used for: the course catalogue, keyed by course code. An in-order traversal
// gives every course sorted by code, and prefixSearch("AI") gives every AI
// course without visiting the whole tree.
//
// Complexity: insert / find / remove O(h), where h is the tree height
// (log n when balanced, n in the worst case). Traversals O(n).

#include <string>

#include "ds/SinglyLinkedList.h"

template <typename K, typename V>
class BST {
public:
    struct Node {
        K key;
        V value;
        Node* left;
        Node* right;
    };

private:
    Node* root;
    int count;

    // Recursive helpers, as in the class file. ------------------------------

    static Node* insert(Node* node, const K& key, const V& value, bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            return new Node{key, value, nullptr, nullptr};
        }
        if (key < node->key) {
            node->left = insert(node->left, key, value, inserted);
        } else if (node->key < key) {
            node->right = insert(node->right, key, value, inserted);
        }
        // equal key: duplicate, nothing inserted
        return node;
    }

    static Node* findMin(Node* node) {
        while (node->left != nullptr) {
            node = node->left;
        }
        return node;
    }

    static Node* deleteNode(Node* node, const K& key, bool& removed) {
        if (node == nullptr) {
            return nullptr;
        }

        if (key < node->key) {
            node->left = deleteNode(node->left, key, removed);
        } else if (node->key < key) {
            node->right = deleteNode(node->right, key, removed);
        } else {
            // Node with only one child or no child
            if (node->left == nullptr) {
                Node* temp = node->right;
                delete node;
                removed = true;
                return temp;
            }
            if (node->right == nullptr) {
                Node* temp = node->left;
                delete node;
                removed = true;
                return temp;
            }

            // Node with two children: copy the in-order successor here,
            // then delete the successor from the right subtree.
            Node* successor = findMin(node->right);
            node->key = successor->key;
            node->value = successor->value;
            node->right = deleteNode(node->right, node->key, removed);
        }
        return node;
    }

    static void destroy(Node* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    static int height(Node* node) {
        if (node == nullptr) return 0;
        int leftHeight = height(node->left);
        int rightHeight = height(node->right);
        return 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
    }

    static void inOrder(Node* node, SinglyLinkedList<V>& out) {
        if (node == nullptr) return;
        inOrder(node->left, out);
        out.insertAtTail(node->value);
        inOrder(node->right, out);
    }

    static void preOrder(Node* node, SinglyLinkedList<V>& out) {
        if (node == nullptr) return;
        out.insertAtTail(node->value);
        preOrder(node->left, out);
        preOrder(node->right, out);
    }

    static void postOrder(Node* node, SinglyLinkedList<V>& out) {
        if (node == nullptr) return;
        postOrder(node->left, out);
        postOrder(node->right, out);
        out.insertAtTail(node->value);
    }

    // In-order walk that only enters subtrees that can hold keys starting with
    // prefix. Keys with the prefix sit next to each other in sorted order, so:
    //   key starts with prefix -> collect it and search both sides
    //   key < prefix           -> matches can only be on the right
    //   key > prefix           -> matches can only be on the left
    static void prefixSearch(Node* node, const std::string& prefix, SinglyLinkedList<V>& out) {
        if (node == nullptr) return;
        bool matches = node->key.compare(0, prefix.size(), prefix) == 0;
        if (matches) {
            prefixSearch(node->left, prefix, out);
            out.insertAtTail(node->value);
            prefixSearch(node->right, prefix, out);
        } else if (node->key < prefix) {
            prefixSearch(node->right, prefix, out);
        } else {
            prefixSearch(node->left, prefix, out);
        }
    }

public:
    BST() : root(nullptr), count(0) {}

    ~BST() { destroy(root); }

    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    // Insert a new key. Returns false if the key is already in the tree.
    bool insert(const K& key, const V& value) {
        bool inserted = false;
        root = insert(root, key, value, inserted);
        if (inserted) count++;
        return inserted;
    }

    // Remove a key. Returns false if the key is not in the tree.
    bool remove(const K& key) {
        bool removed = false;
        root = deleteNode(root, key, removed);
        if (removed) count--;
        return removed;
    }

    // Pointer to the value stored for key, or nullptr. O(h), iterative.
    V* find(const K& key) const {
        Node* current = root;
        while (current != nullptr) {
            if (key < current->key) {
                current = current->left;
            } else if (current->key < key) {
                current = current->right;
            } else {
                return &current->value;
            }
        }
        return nullptr;
    }

    bool contains(const K& key) const { return find(key) != nullptr; }

    // Values in sorted key order.
    void inOrder(SinglyLinkedList<V>& out) const { inOrder(root, out); }
    void preOrder(SinglyLinkedList<V>& out) const { preOrder(root, out); }
    void postOrder(SinglyLinkedList<V>& out) const { postOrder(root, out); }

    // Values whose key starts with prefix, in sorted order (keys must be strings).
    void prefixSearch(const std::string& prefix, SinglyLinkedList<V>& out) const {
        prefixSearch(root, prefix, out);
    }

    void clear() {
        destroy(root);
        root = nullptr;
        count = 0;
    }

    int size() const { return count; }
    bool isEmpty() const { return root == nullptr; }
    int height() const { return height(root); }

    // For drawing the tree in the GUI.
    Node* getRoot() const { return root; }
};

#endif // BST_H
