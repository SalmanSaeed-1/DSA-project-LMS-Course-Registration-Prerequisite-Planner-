#ifndef DOUBLY_LINKED_LIST_H
#define DOUBLY_LINKED_LIST_H

// Doubly linked list with head and tail pointers.
// Based on doubleLinkList (2).cpp from class, made into a template.
//
// Used for: class lists (rosters). Walking forward from the head gives
// registration order; walking backward from the tail gives latest first.
//
// Complexity: insert/delete at head or tail O(1), search/remove O(n).

template <typename T>
class DoublyLinkedList {
public:
    struct Node {
        T data;
        Node* prev;
        Node* next;
    };

private:
    Node* head;
    Node* tail;
    int count;

    // Take a node out of the list and free it. O(1)
    void unlink(Node* node) {
        if (node->prev != nullptr) {
            node->prev->next = node->next;
        } else {
            head = node->next;
        }
        if (node->next != nullptr) {
            node->next->prev = node->prev;
        } else {
            tail = node->prev;
        }
        delete node;
        count--;
    }

public:
    DoublyLinkedList() : head(nullptr), tail(nullptr), count(0) {}

    ~DoublyLinkedList() { clear(); }

    // Copying would make two lists share the same nodes, so it is not allowed.
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    // Insert at head. O(1)
    void insertAtHead(const T& value) {
        Node* newNode = new Node{value, nullptr, head};
        if (head != nullptr) {
            head->prev = newNode;
        }
        head = newNode;
        if (tail == nullptr) {   // first node
            tail = newNode;
        }
        count++;
    }

    // Insert at tail. O(1)
    void insertAtTail(const T& value) {
        Node* newNode = new Node{value, tail, nullptr};
        if (tail != nullptr) {
            tail->next = newNode;
        }
        tail = newNode;
        if (head == nullptr) {   // first node
            head = newNode;
        }
        count++;
    }

    // Insert at a 1-based position (size() + 1 appends). Returns false if the
    // position is out of range. O(n)
    bool insertAtSpecificLocation(const T& value, int position) {
        if (position < 1 || position > count + 1) {
            return false;
        }
        if (position == 1) {
            insertAtHead(value);
            return true;
        }
        if (position == count + 1) {
            insertAtTail(value);
            return true;
        }

        Node* current = head;
        for (int i = 1; i < position - 1; i++) {   // move to (position-1)th node
            current = current->next;
        }
        // current->next exists because position <= count here.
        Node* newNode = new Node{value, current, current->next};
        current->next->prev = newNode;
        current->next = newNode;
        count++;
        return true;
    }

    // Delete at head. Returns false if the list is empty. O(1)
    bool deleteAtHead() {
        if (head == nullptr) {
            return false;
        }
        unlink(head);
        return true;
    }

    // Delete at tail. Returns false if the list is empty. O(1)
    bool deleteAtTail() {
        if (tail == nullptr) {
            return false;
        }
        unlink(tail);
        return true;
    }

    // Delete the node at a 1-based position. Returns false if out of range. O(n)
    bool deleteAtSpecificLocation(int position) {
        if (position < 1 || position > count) {
            return false;
        }
        Node* current = head;
        for (int i = 1; i < position; i++) {
            current = current->next;
        }
        unlink(current);
        return true;
    }

    // Remove the first node equal to value. Returns false if not found. O(n)
    bool removeValue(const T& value) {
        for (Node* current = head; current != nullptr; current = current->next) {
            if (current->data == value) {
                unlink(current);
                return true;
            }
        }
        return false;
    }

    // Linear search. Returns a pointer to the stored item, or nullptr. O(n)
    T* find(const T& value) {
        for (Node* current = head; current != nullptr; current = current->next) {
            if (current->data == value) {
                return &current->data;
            }
        }
        return nullptr;
    }

    bool contains(const T& value) const {
        for (Node* current = head; current != nullptr; current = current->next) {
            if (current->data == value) {
                return true;
            }
        }
        return false;
    }

    // Delete every node.
    void clear() {
        while (head != nullptr) {
            Node* temp = head;
            head = head->next;
            delete temp;
        }
        tail = nullptr;
        count = 0;
    }

    bool isEmpty() const { return head == nullptr; }
    int size() const { return count; }

    // Forward:  for (auto* n = list.getHead(); n; n = n->next)
    // Backward: for (auto* n = list.getTail(); n; n = n->prev)
    Node* getHead() const { return head; }
    Node* getTail() const { return tail; }
};

#endif // DOUBLY_LINKED_LIST_H
