#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H

// Queue stored in a circular array.
// Based on Queue-1.cpp from class. The class version was a linear array: after
// a deQueue, `front` moved forward but freed slots were never reused, and
// isFull() could return false while `rear` was already at the last index, so
// the next enQueue wrote past the end of the array. Here both indexes wrap
// around with % capacity, and the array doubles in size when it is full.
//
// Used for: BFS (courses that depend on a course) and Kahn's topological sort
// (semester planner).
//
// Complexity: enqueue O(1) amortised, dequeue O(1), peek O(1).

template <typename T>
class CircularQueue {
private:
    T* items;
    int capacity;
    int front;   // index of the first element
    int rear;    // index of the last element
    int count;   // number of elements stored

    // Double the capacity and copy the elements across in queue order. O(n)
    void grow() {
        int newCapacity = capacity * 2;
        T* bigger = new T[newCapacity];
        for (int i = 0; i < count; i++) {
            bigger[i] = items[(front + i) % capacity];
        }
        delete[] items;
        items = bigger;
        capacity = newCapacity;
        front = 0;
        rear = count - 1;
    }

public:
    explicit CircularQueue(int size = 16)
        : items(nullptr), capacity(size < 1 ? 1 : size), front(0), rear(-1), count(0) {
        items = new T[capacity];
    }

    ~CircularQueue() { delete[] items; }

    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    void enqueue(const T& value) {
        if (isFull()) {
            grow();
        }
        rear = (rear + 1) % capacity;
        items[rear] = value;
        count++;
    }

    // Remove the front element into `out`. Returns false if the queue is empty.
    bool dequeue(T& out) {
        if (isEmpty()) {
            return false;
        }
        out = items[front];
        front = (front + 1) % capacity;
        count--;
        return true;
    }

    // Copy the front element into `out` without removing it.
    bool peek(T& out) const {
        if (isEmpty()) {
            return false;
        }
        out = items[front];
        return true;
    }

    void clear() {
        front = 0;
        rear = -1;
        count = 0;
    }

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == capacity; }
    int size() const { return count; }
};

#endif // CIRCULAR_QUEUE_H
