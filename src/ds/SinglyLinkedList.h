#ifndef SINGLY_LINKED_LIST_H
#define SINGLY_LINKED_LIST_H

// Singly linked list with head and tail pointers.
// Based on singleLinkedList (1).cpp from class, made into a template so it can
// hold any type (course codes, transcript records, ...).
//
// Used for: student transcripts and current-semester courses.
//
// Complexity: insert at head/tail O(1), search/remove O(n).

template <typename T>
class SinglyLinkedList {
public:
    struct Node {
        T data;
        Node* next;
    };

private:
    Node* head;
    Node* tail;
    int count;

public:
    SinglyLinkedList() : head(nullptr), tail(nullptr), count(0) {}

    ~SinglyLinkedList() { clear(); }

    // Copying would make two lists share the same nodes, so it is not allowed.
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    // Add a node at the front of the list. O(1)
    void insertAtHead(const T& value) {
        Node* newNode = new Node{value, head};
        head = newNode;
        if (tail == nullptr) {
            tail = newNode;
        }
        count++;
    }

    // Add a node at the end of the list. O(1)
    void insertAtTail(const T& value) {
        Node* newNode = new Node{value, nullptr};
        if (tail == nullptr) {
            head = tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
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
        current->next = new Node{value, current->next};
        count++;
        return true;
    }

    // Delete the first node. Returns false if the list is empty. O(1)
    bool deleteAtHead() {
        if (head == nullptr) {
            return false;
        }
        Node* temp = head;
        head = head->next;
        delete temp;
        if (head == nullptr) {
            tail = nullptr;
        }
        count--;
        return true;
    }

    // Delete the last node. Returns false if the list is empty. O(n)
    bool deleteAtTail() {
        if (head == nullptr) {
            return false;
        }
        if (head == tail) {   // only one node
            delete head;
            head = tail = nullptr;
            count--;
            return true;
        }

        Node* current = head;
        while (current->next != tail) {   // move to second-last node
            current = current->next;
        }
        delete tail;
        tail = current;
        tail->next = nullptr;
        count--;
        return true;
    }

    // Delete the node at a 1-based position. Returns false if out of range. O(n)
    bool deleteAtSpecificLocation(int position) {
        if (position < 1 || position > count) {
            return false;
        }
        if (position == 1) {
            return deleteAtHead();
        }

        Node* current = head;
        for (int i = 1; i < position - 1; i++) {   // move to (position-1)th node
            current = current->next;
        }
        Node* temp = current->next;
        current->next = temp->next;
        if (temp == tail) {
            tail = current;
        }
        delete temp;
        count--;
        return true;
    }

    // Remove the first node equal to value. Returns false if not found. O(n)
    bool removeValue(const T& value) {
        Node* previous = nullptr;
        Node* current = head;
        while (current != nullptr && !(current->data == value)) {
            previous = current;
            current = current->next;
        }
        if (current == nullptr) {
            return false;
        }

        if (previous == nullptr) {
            head = current->next;
        } else {
            previous->next = current->next;
        }
        if (current == tail) {
            tail = previous;
        }
        delete current;
        count--;
        return true;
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

    // For walking the list: for (auto* n = list.getHead(); n; n = n->next)
    Node* getHead() const { return head; }
    Node* getTail() const { return tail; }
};

#endif // SINGLY_LINKED_LIST_H
