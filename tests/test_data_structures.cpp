// Console tests for the core data structures. Run: ds_tests (or ctest).
// Where a class file had a main() with expected output in comments, the same
// sequence of operations is checked here.

#include <iostream>
#include <string>

#include "ds/ArrayStack.h"
#include "ds/CircularQueue.h"
#include "ds/DoublyLinkedList.h"
#include "ds/LinkedQueue.h"
#include "ds/LinkedStack.h"
#include "ds/SinglyLinkedList.h"

static int checks = 0;
static int failures = 0;

#define CHECK(condition)                                                     \
    do {                                                                     \
        checks++;                                                            \
        if (!(condition)) {                                                  \
            failures++;                                                      \
            std::cout << "  FAIL line " << __LINE__ << ": " #condition "\n"; \
        }                                                                    \
    } while (0)

static std::string toText(int value) { return std::to_string(value); }
static std::string toText(const std::string& value) { return value; }

// Walk linked nodes forward (next) and join their data with commas.
template <typename NodeT>
static std::string walkForward(NodeT* node) {
    std::string out;
    for (; node != nullptr; node = node->next) {
        if (!out.empty()) out += ",";
        out += toText(node->data);
    }
    return out;
}

// Walk doubly linked nodes backward (prev).
template <typename NodeT>
static std::string walkBackward(NodeT* node) {
    std::string out;
    for (; node != nullptr; node = node->prev) {
        if (!out.empty()) out += ",";
        out += toText(node->data);
    }
    return out;
}

static void testSinglyLinkedList() {
    std::cout << "SinglyLinkedList\n";
    SinglyLinkedList<int> list;
    CHECK(list.isEmpty());
    CHECK(!list.deleteAtHead());
    CHECK(!list.deleteAtTail());

    // Same steps as main() in singleLinkedList (1).cpp
    list.insertAtHead(10);
    list.insertAtHead(20);
    list.insertAtHead(30);
    list.insertAtTail(40);
    list.insertAtTail(50);
    CHECK(walkForward(list.getHead()) == "30,20,10,40,50");

    CHECK(list.insertAtSpecificLocation(25, 3));
    CHECK(walkForward(list.getHead()) == "30,20,25,10,40,50");

    CHECK(list.deleteAtHead());
    CHECK(walkForward(list.getHead()) == "20,25,10,40,50");

    CHECK(list.deleteAtTail());
    CHECK(walkForward(list.getHead()) == "20,25,10,40");

    CHECK(list.deleteAtSpecificLocation(2));
    CHECK(walkForward(list.getHead()) == "20,10,40");
    CHECK(list.size() == 3);

    // Out-of-range positions are refused.
    CHECK(!list.insertAtSpecificLocation(99, 0));
    CHECK(!list.insertAtSpecificLocation(99, 5));
    CHECK(!list.deleteAtSpecificLocation(4));
    CHECK(list.size() == 3);

    // Inserting at size()+1 appends and moves the tail.
    CHECK(list.insertAtSpecificLocation(60, 4));
    CHECK(list.getTail()->data == 60);

    // Search and remove by value; removing the tail must update tail.
    CHECK(list.contains(10));
    CHECK(!list.contains(99));
    int* found = list.find(40);
    CHECK(found != nullptr && *found == 40);
    CHECK(list.removeValue(60));
    CHECK(list.getTail()->data == 40);
    list.insertAtTail(70);
    CHECK(walkForward(list.getHead()) == "20,10,40,70");
    CHECK(list.removeValue(20));
    CHECK(!list.removeValue(20));
    CHECK(walkForward(list.getHead()) == "10,40,70");

    // Removing the only element empties the list.
    list.clear();
    CHECK(list.isEmpty() && list.size() == 0 && list.getTail() == nullptr);
    list.insertAtTail(5);
    CHECK(list.removeValue(5));
    CHECK(list.isEmpty() && list.getTail() == nullptr);

    // Works with strings too (e.g. course codes).
    SinglyLinkedList<std::string> codes;
    codes.insertAtTail("CS101");
    codes.insertAtTail("CS102");
    CHECK(codes.contains("CS102"));
    CHECK(walkForward(codes.getHead()) == "CS101,CS102");
}

static void testDoublyLinkedList() {
    std::cout << "DoublyLinkedList\n";
    DoublyLinkedList<int> list;
    CHECK(list.isEmpty());
    CHECK(!list.deleteAtHead());

    // Same steps as main() in doubleLinkList (2).cpp
    list.insertAtHead(10);
    list.insertAtHead(20);
    list.insertAtTail(30);
    list.insertAtTail(40);
    CHECK(walkForward(list.getHead()) == "20,10,30,40");
    CHECK(walkBackward(list.getTail()) == "40,30,10,20");

    CHECK(list.insertAtSpecificLocation(25, 3));
    CHECK(walkForward(list.getHead()) == "20,10,25,30,40");
    CHECK(walkBackward(list.getTail()) == "40,30,25,10,20");

    CHECK(list.deleteAtHead());
    CHECK(walkForward(list.getHead()) == "10,25,30,40");

    CHECK(list.deleteAtTail());
    CHECK(walkForward(list.getHead()) == "10,25,30");

    CHECK(list.deleteAtSpecificLocation(2));
    CHECK(walkForward(list.getHead()) == "10,30");
    CHECK(walkBackward(list.getTail()) == "30,10");

    CHECK(!list.deleteAtSpecificLocation(3));
    CHECK(!list.insertAtSpecificLocation(1, 4));

    // removeValue keeps both directions consistent.
    list.insertAtTail(50);
    CHECK(list.removeValue(30));
    CHECK(walkForward(list.getHead()) == "10,50");
    CHECK(walkBackward(list.getTail()) == "50,10");
    CHECK(list.removeValue(50));
    CHECK(walkBackward(list.getTail()) == "10");
    CHECK(list.removeValue(10));
    CHECK(list.isEmpty() && list.getHead() == nullptr && list.getTail() == nullptr);
    CHECK(list.size() == 0);
}

static void testArrayStack() {
    std::cout << "ArrayStack\n";
    ArrayStack<int> stack(2);   // tiny capacity to force growing
    int value = 0;
    CHECK(stack.isEmpty());
    CHECK(!stack.pop(value));
    CHECK(!stack.peek(value));

    for (int i = 1; i <= 5; i++) {
        stack.push(i * 10);
    }
    CHECK(stack.size() == 5);
    CHECK(stack.capacity() >= 5);
    CHECK(stack.peek(value) && value == 50);

    std::string order;
    while (stack.pop(value)) {
        order += toText(value) + " ";
    }
    CHECK(order == "50 40 30 20 10 ");
    CHECK(stack.isEmpty());
}

static void testLinkedStack() {
    std::cout << "LinkedStack\n";
    LinkedStack<std::string> stack;
    std::string value;
    CHECK(!stack.pop(value));

    stack.push("CS101");
    stack.push("CS102");
    stack.push("CS201");
    CHECK(stack.size() == 3);
    CHECK(walkForward(stack.getTop()) == "CS201,CS102,CS101");
    CHECK(stack.peek(value) && value == "CS201");

    CHECK(stack.pop(value) && value == "CS201");
    CHECK(stack.pop(value) && value == "CS102");
    CHECK(stack.size() == 1);
    stack.clear();
    CHECK(stack.isEmpty() && stack.size() == 0);
}

static void testCircularQueue() {
    std::cout << "CircularQueue\n";
    int value = 0;

    // The case that broke Queue-1.cpp: fill, dequeue one, enqueue again.
    CircularQueue<int> queue(5);
    for (int i = 1; i <= 5; i++) {
        queue.enqueue(i * 10);
    }
    CHECK(queue.isFull());
    CHECK(queue.dequeue(value) && value == 10);
    queue.enqueue(60);   // reuses the freed slot (wraps around)
    CHECK(queue.size() == 5);

    std::string order;
    while (queue.dequeue(value)) {
        order += toText(value) + " ";
    }
    CHECK(order == "20 30 40 50 60 ");
    CHECK(queue.isEmpty());
    CHECK(!queue.dequeue(value));

    // Growing while the data wraps around keeps queue order.
    CircularQueue<int> small(3);
    small.enqueue(1);
    small.enqueue(2);
    small.enqueue(3);
    small.dequeue(value);   // front moves to index 1
    small.enqueue(4);       // wraps to index 0
    small.enqueue(5);       // full -> grows
    small.enqueue(6);
    CHECK(small.peek(value) && value == 2);
    order.clear();
    while (small.dequeue(value)) {
        order += toText(value) + " ";
    }
    CHECK(order == "2 3 4 5 6 ");
}

static void testLinkedQueue() {
    std::cout << "LinkedQueue\n";
    LinkedQueue<std::string> waitlist;
    std::string value;
    CHECK(!waitlist.dequeue(value));

    waitlist.enqueue("2023101");
    waitlist.enqueue("2023102");
    waitlist.enqueue("2023103");
    waitlist.enqueue("2023104");
    CHECK(waitlist.size() == 4);
    CHECK(waitlist.positionOf("2023103") == 3);
    CHECK(waitlist.positionOf("9999999") == 0);

    // A student in the middle leaves; everyone behind moves up.
    CHECK(waitlist.remove("2023102"));
    CHECK(waitlist.positionOf("2023103") == 2);
    CHECK(walkForward(waitlist.getFront()) == "2023101,2023103,2023104");

    // Removing the last student must update rear.
    CHECK(waitlist.remove("2023104"));
    waitlist.enqueue("2023105");
    CHECK(walkForward(waitlist.getFront()) == "2023101,2023103,2023105");

    CHECK(waitlist.dequeue(value) && value == "2023101");
    CHECK(waitlist.peek(value) && value == "2023103");

    // Empty it completely, then use it again.
    while (waitlist.dequeue(value)) {
    }
    CHECK(waitlist.isEmpty() && waitlist.size() == 0);
    waitlist.enqueue("2023106");
    CHECK(waitlist.positionOf("2023106") == 1);
    CHECK(!waitlist.remove("2023101"));
}

int main() {
    testSinglyLinkedList();
    testDoublyLinkedList();
    testArrayStack();
    testLinkedStack();
    testCircularQueue();
    testLinkedQueue();

    std::cout << "\n" << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
