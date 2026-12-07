#ifndef LINKED_QUEUE_H
#define LINKED_QUEUE_H

// Queue built on a singly linked list with front and rear pointers.
// Based on Queue-2.cpp from class (Insert / Delete), made into a template
// class so every course section can have its own waitlist.
//
// Used for: course waitlists. Besides normal enqueue/dequeue, a waitlist needs
// to show a student's position and let a student leave from the middle.
//
// Complexity: enqueue O(1), dequeue O(1), positionOf / remove O(n).

template <typename T>
class LinkedQueue {
public:
    struct Node {
        T data;
        Node* next;
    };

private:
    Node* front;
    Node* rear;
    int count;

public:
    LinkedQueue() : front(nullptr), rear(nullptr), count(0) {}

    ~LinkedQueue() { clear(); }

    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    // Add at the rear. O(1)
    void enqueue(const T& value) {
        Node* newNode = new Node{value, nullptr};
        if (rear == nullptr) {
            front = rear = newNode;
        } else {
            rear->next = newNode;
            rear = newNode;
        }
        count++;
    }

    // Remove the front element into `out`. Returns false if the queue is empty. O(1)
    bool dequeue(T& out) {
        if (front == nullptr) {
            return false;
        }
        Node* temp = front;
        out = temp->data;
        front = front->next;
        if (front == nullptr) {
            rear = nullptr;
        }
        delete temp;
        count--;
        return true;
    }

    // Copy the front element into `out` without removing it.
    bool peek(T& out) const {
        if (front == nullptr) {
            return false;
        }
        out = front->data;
        return true;
    }

    // 1-based position of value in the queue (1 = next in line), or 0 if it
    // is not in the queue. Linear search, O(n).
    int positionOf(const T& value) const {
        int position = 1;
        for (Node* current = front; current != nullptr; current = current->next) {
            if (current->data == value) {
                return position;
            }
            position++;
        }
        return 0;
    }

    bool contains(const T& value) const { return positionOf(value) != 0; }

    // Remove value from anywhere in the queue (a student leaving the
    // waitlist). Returns false if not found. O(n)
    bool remove(const T& value) {
        Node* previous = nullptr;
        Node* current = front;
        while (current != nullptr && !(current->data == value)) {
            previous = current;
            current = current->next;
        }
        if (current == nullptr) {
            return false;
        }

        if (previous == nullptr) {
            front = current->next;
        } else {
            previous->next = current->next;
        }
        if (current == rear) {
            rear = previous;
        }
        delete current;
        count--;
        return true;
    }

    void clear() {
        while (front != nullptr) {
            Node* temp = front;
            front = front->next;
            delete temp;
        }
        rear = nullptr;
        count = 0;
    }

    bool isEmpty() const { return front == nullptr; }
    int size() const { return count; }

    // For walking from front to rear: for (auto* n = q.getFront(); n; n = n->next)
    Node* getFront() const { return front; }
};

#endif // LINKED_QUEUE_H
