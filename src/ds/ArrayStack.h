#ifndef ARRAY_STACK_H
#define ARRAY_STACK_H

// Stack stored in a dynamically allocated array.
// Based on stack-2.cpp (and stack-1-Arrays.cpp) from class, made into a
// template. Instead of reporting "Stack Overflow" when full, the array doubles
// in size, so the stack never refuses a push.
//
// Used for: undo of the student's last add / drop / waitlist action.
//
// Complexity: push O(1) amortised, pop O(1), peek O(1).

template <typename T>
class ArrayStack {
private:
    T* stackArray;   // dynamically allocated array
    int maxSize;     // current capacity of the array
    int top;         // index of the top element, -1 when empty

    // Double the capacity and copy the elements across. O(n)
    void grow() {
        int newSize = maxSize * 2;
        T* bigger = new T[newSize];
        for (int i = 0; i <= top; i++) {
            bigger[i] = stackArray[i];
        }
        delete[] stackArray;
        stackArray = bigger;
        maxSize = newSize;
    }

public:
    explicit ArrayStack(int size = 16)
        : stackArray(nullptr), maxSize(size < 1 ? 1 : size), top(-1) {
        stackArray = new T[maxSize];
    }

    ~ArrayStack() { delete[] stackArray; }

    ArrayStack(const ArrayStack&) = delete;
    ArrayStack& operator=(const ArrayStack&) = delete;

    // Push element onto the stack.
    void push(const T& value) {
        if (isFull()) {
            grow();
        }
        stackArray[++top] = value;
    }

    // Pop the top element into `out`. Returns false if the stack is empty.
    bool pop(T& out) {
        if (isEmpty()) {
            return false;
        }
        out = stackArray[top--];
        return true;
    }

    // Copy the top element into `out` without removing it.
    bool peek(T& out) const {
        if (isEmpty()) {
            return false;
        }
        out = stackArray[top];
        return true;
    }

    bool isEmpty() const { return top == -1; }
    bool isFull() const { return top == maxSize - 1; }
    int size() const { return top + 1; }
    int capacity() const { return maxSize; }
    void clear() { top = -1; }
};

#endif // ARRAY_STACK_H
