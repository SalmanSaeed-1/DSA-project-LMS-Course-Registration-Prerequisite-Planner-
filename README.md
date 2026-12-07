# LMS – Course Registration & Prerequisite Planner

CS-214 Data Structures & Algorithms semester project (C++ with a Qt GUI).

The LMS – Course Registration &amp; Prerequisite Planner is a university system where students register for courses and plan their degree. Before allowing a registration, the system checks prerequisites, the credit-hour limit and seat availability. When a section is full, students join a waitlist that moves up automatically when a seat becomes free.

All data structures are implemented from scratch, without C++ library containers. Qt is used only to draw the windows; the project logic lives in plain C++.

## Project structure

```
src/
  ds/          data structures (from scratch, templates)
  gui/         Qt windows
  main.cpp     starts the GUI
tests/         console tests for the data structures
```

## Data structures

| Structure | File | Used for |
|---|---|---|
| Singly linked list | `src/ds/SinglyLinkedList.h` | Transcripts, current-semester courses |
| Doubly linked list | `src/ds/DoublyLinkedList.h` | Class lists (forward and backward) |
| Stack (array) | `src/ds/ArrayStack.h` | Undo of add / drop |
| Stack (linked list) | `src/ds/LinkedStack.h` | DFS topological sort |
| Queue (circular array) | `src/ds/CircularQueue.h` | BFS and Kahn's algorithm |
| Queue (linked list) | `src/ds/LinkedQueue.h` | Course waitlists |

## Building (Windows, MSYS2 UCRT64)

Requires MSYS2 with the UCRT64 packages `qt6-base`, `cmake` and `ninja`.

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
.\build\LMSPlanner.exe
```

The project can also be opened in Qt Creator by opening `CMakeLists.txt`.

## Progress

- **Day 1:** CMake + Qt project skeleton, main window, and the basic data structures (singly and doubly linked lists, array and linked-list stacks, circular-array and linked-list queues) with console tests.
