#ifndef LINKED_STACK_H
#define LINKED_STACK_H

// Stack built on a singly linked list (push = insertAtHead, pop = deleteAtHead).
// Based on stack-2-Linklist.cpp / stack_work_1.cpp from class, made into a
// template class. Changes from the class version:
//   - pop() now deletes the removed node (the original leaked it);
//   - `top` is a member instead of a global, so many stacks can exist at once.
//
// Used for: DFS topological sort (curriculum order).
//
// Complexity: push O(1), pop O(1), peek O(1).

template <typename T>
class LinkedStack {
public:
    struct Node {
        T data;
        Node* next;
    };

private:
    Node* top;
    int count;

public:
    LinkedStack() : top(nullptr), count(0) {}

    ~LinkedStack() { clear(); }

    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    void push(const T& value) {
        Node* newNode = new Node{value, top};
        top = newNode;
        count++;
    }

    // Pop the top element into `out`. Returns false if the stack is empty.
    bool pop(T& out) {
        if (top == nullptr) {
            return false;
        }
        Node* temp = top;
        out = temp->data;
        top = top->next;
        delete temp;
        count--;
        return true;
    }

    // Copy the top element into `out` without removing it.
    bool peek(T& out) const {
        if (top == nullptr) {
            return false;
        }
        out = top->data;
        return true;
    }

    void clear() {
        while (top != nullptr) {
            Node* temp = top;
            top = top->next;
            delete temp;
        }
        count = 0;
    }

    bool isEmpty() const { return top == nullptr; }
    int size() const { return count; }

    // For walking from top to bottom: for (auto* n = s.getTop(); n; n = n->next)
    Node* getTop() const { return top; }
};

#endif // LINKED_STACK_H
