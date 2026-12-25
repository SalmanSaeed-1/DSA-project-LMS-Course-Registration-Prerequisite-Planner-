# LMS – Course Registration & Prerequisite Planner

Members : Muhammad Salman Saeed(2025614)
          Muhammad Hassan(2025537)

CS-214 Data Structures & Algorithms semester project (C++ with a Qt GUI).

The LMS – Course Registration &amp; Prerequisite Planner is a university system where students register for courses and plan their degree. Before allowing a registration, the system checks prerequisites, the credit-hour limit and seat availability. When a section is full, students join a waitlist that moves up automatically when a seat becomes free.

No C++ library containers are used: all data structures are in `src/ds`. The linked lists, stacks, queues, binary search tree and the three sorts are based on the class files, made into templates and changed where the project needed it. The class files had no hash map or graph, so those two were written for this project. Qt is used only to draw the windows; the project logic lives in plain C++.

## Project structure

```
src/
  ds/          data structures (templates, no library containers)
  core/        project logic: courses, students, users, grades, file storage,
               registration rules and the prerequisite planner
  gui/         Qt windows: login, student, faculty and admin pages, and the
               theme (Theme.cpp: colours and style sheet)
  main.cpp     loads the data and starts the GUI
data/          sample data (text files, one record per line, fields separated by |)
tests/         console tests (lms_tests), one file per area
```

## Data files

| File | Format |
|---|---|
| `users.txt` | `role|username|name|password hash` (role is faculty or admin) |
| `students.txt` | `regNo|name|password hash` |
| `courses.txt` | `code|title|credits|capacity|teacher` |
| `prerequisites.txt` | `course|prerequisite` |
| `enrollments.txt` | `course|regNo` (class list order) |
| `waitlists.txt` | `course|regNo` (first in line first) |
| `transcripts.txt` | `regNo|course|grade|credits` (oldest attempt first) |

The sample data has 25 courses of a BS AI program, 26 prerequisites, 5 faculty, 1 admin (`admin`) and 11 students (registration numbers 2022101 to 2024103). All names are made up.

Passwords are never stored as typed. The files keep a hash (`src/core/Password.cpp`): the 64-bit FNV-1a hash of `id:password`, written as 16 hex digits. The account id works as a salt, so two people with the same password get different hashes. An empty hash is an account without a password, which cannot log in. Sample passwords: every student `student123`, every faculty member `faculty123`, the admin `admin123`.

## Data structures

| Structure | File | Used for |
|---|---|---|
| Singly linked list | `src/ds/SinglyLinkedList.h` | Transcripts, current-semester courses |
| Doubly linked list | `src/ds/DoublyLinkedList.h` | Class lists (forward and backward) |
| Stack (array) | `src/ds/ArrayStack.h` | Undo of add / drop |
| Stack (linked list) | `src/ds/LinkedStack.h` | DFS topological sort (curriculum order) |
| Queue (circular array) | `src/ds/CircularQueue.h` | BFS (impact of failing) and Kahn's algorithm (semester plan) |
| Queue (linked list) | `src/ds/LinkedQueue.h` | Course waitlists |
| Hash map (chaining) | `src/ds/HashMap.h` | Students, users, course code lookup |
| Hash function (FNV-1a) | `src/core/Password.cpp` | Password hashes |
| Binary search tree | `src/ds/BST.h` | Course catalogue sorted by code, department search |
| Graph (adjacency lists) | `src/ds/Graph.h` | Course prerequisites |
| Merge sort (recursive) | `src/ds/Sorting.h` | Merit list by CGPA |
| Insertion sort | `src/ds/Sorting.h` | Most demanded courses |
| Bubble sort | `src/ds/Sorting.h` | Class list by name |
| Arrays + linear search | `src/core/Grades.cpp`, `University` | Grade table, course storage |

The three sorts take a comparison function and are stable (equal items keep their order). They work on arrays: a report copies the records it needs into an array, sorts it, and returns the result as a list.

## Graph algorithms

| Algorithm | Where | Used for |
|---|---|---|
| Recursive DFS (path search) | `Graph::findPath` | Refusing a prerequisite that would create a loop |
| Recursive DFS (three colours) | `Graph::findCycle` | Admin cycle check |
| DFS topological sort + linked-list stack | `Graph::topologicalSortDFS` | Curriculum order |
| BFS + circular-array queue | `Graph::dependentsBFS` | Impact of failing a course |
| Recursive DFS | `Planner::prerequisiteTree` | Prerequisite tree marked passed / taking now / not passed |
| Recursive DFS (post-order) | `Planner::checkCourse` | Courses still needed before a course, in order |
| Kahn's algorithm + circular-array queue | `Planner::planSemesters` | Semester-by-semester plan, at most 18 credits a semester |

With V courses and E prerequisites, they run in O(V + E) time, except for two:

- **Prerequisite tree:** O(T), where T is the number of lines in the tree. A course needed by two others is shown under both, so T can be larger than V + E.
- **Semester plan:** about O(S * V + E) for S semesters, because a ready course that does not fit in 18 credits is looked at again in the next semester.

In the semester plan, a course unlocked by this semester's courses always waits for the next semester, because its prerequisites must be passed first.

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

## Using the program

Choose Student, Faculty or Admin, then enter your ID and password: students use their registration number, faculty and admin their username. Sample accounts: student `2024101` / `student123` (Ali Raza), faculty `dr.ayesha` / `faculty123`, admin `admin` / `admin123`. The login page shows the sample account for the chosen role; click it to fill both fields. A wrong login only says "wrong ID or password", so nobody can find out which accounts exist by guessing.

Every page starts with a blue box saying how to use it. Main actions are blue buttons, drop and delete are red, and a button stays grey until you have selected what it acts on.

| Role | Pages |
|---|---|
| Student | Cards at the top: CGPA, credits earned, credits this semester, waitlists. **Register for courses:** search by department; the Status column shows in colour whether you can register (green), the course is full (amber), you cannot yet (red) or it is already yours (blue). Click a course to see its details and the right button: register, join the waitlist, drop or leave. **My courses:** a Drop / Leave button on each row. **Transcript:** grades, CGPA, save to a file. **Degree planner:** prerequisite tree in colour, whether you can take a course, and your semester plan. **Undo my last change** in the top right. |
| Faculty | Choose your course, see its class list (registration order, latest first or by name) and waitlist. Click a student, pick a grade and press "Give ... to ...". |
| Admin | **Courses:** search by department or code, add a course (form), and for the selected course change seats or teacher and add a prerequisite. **Students / Faculty:** add (form, with the person's first password), give the selected person a new password, and delete. **Reports:** merit list, most demanded courses, full sections. **Prerequisite graph:** impact of failing a course, prerequisite tree, curriculum order, cycle check. |

The program works on its own copy of the data in `build/data`, copied from `data/` the first time it runs, so the sample data in `data/` stays as it is. Everything is saved when you log out or close the window. Saved transcripts go to `build/data/exports`. To start again from the sample data, close the program and delete `build/data`. Do the same if `build/data` was made before Day 9: older files have no passwords and the program will not load them.

## Progress

- **Day 1:** CMake + Qt project skeleton, main window, and the basic data structures (singly and doubly linked lists, array and linked-list stacks, circular-array and linked-list queues) with console tests.
- **Day 2:** Hash map with chaining (rehashes at load factor 0.75), binary search tree for the course catalogue with prefix search by department, and the prerequisite graph with adjacency lists in both directions. Tests split into one file per area.
- **Day 3:** Core model: courses (class list as doubly linked list, waitlist as queue), students (enrolled and waitlisted courses, transcript, CGPA with retakes), faculty and admin accounts, grade table (array + linear search). `University` keeps the hash maps, catalogue BST and prerequisite graph in step. All data is saved to and loaded from text files, with sample data and tests that check the sample data follows the registration rules.
- **Day 4:** Registration logic (`src/core/Registration.cpp`): eligibility check (prerequisites from the graph, already passed / registered / waitlisted, 18-credit limit), registration or waitlist with position, drop, leave waitlist, automatic promotion of the first eligible waitlisted student (ineligible ones are skipped but keep their place), undo of the last action using the student's array stack, and admin capacity changes that fill new seats from the waitlist.
- **Day 5:** Prerequisite planner (`src/core/Planner.cpp`) and graph algorithms. Adding a prerequisite that would create a loop is now refused, with the loop in the message. Students get the prerequisite tree of a course (each course marked passed / taking now / not passed), an eligibility check listing what is still needed and in which order, the courses they can take now, and a semester-by-semester plan for the rest of the degree or up to one target course. Admin gets the cycle check, the curriculum order and the impact of failing a course (in the sample data, failing CS102 delays 13 courses, 40 credits).
- **Day 6:** Sorting and reports (`src/ds/Sorting.h`, `src/core/Reports.cpp`). Merge, insertion and bubble sort from the class files as templates (merge sort no longer uses variable-length arrays; bubble sort stops early when a pass makes no swap). Reports: merit list by CGPA (equal CGPAs share a rank), most demanded courses (registered + waitlisted), full sections, and class lists in registration order, latest first or by name. Transcripts as text and saved to a file. Faculty grade entry moves the course to the transcript (only the course's teacher can grade it). Admin can delete students (freed seats go to the waitlist), delete faculty once their courses have another teacher, and change a course's teacher.
- **Day 7:** Qt GUI (`src/gui/`). Login page by role, then a page for each role: the student page (catalogue with search and a status for each course, my courses, transcript, planner with the prerequisite tree in colour and the semester plan, undo), the faculty page (class lists in three orders, waitlist, grade entry) and the admin page (courses, students, faculty, reports, prerequisite graph). The GUI only calls the core classes; every rule stays in `src/core`. Data is saved on logout and when the window is closed; if a file cannot be loaded, the program stops instead of saving over it.
- **Day 8:** Clearer GUI design: one theme for the whole program, a blue hint box at the top of every page, coloured statuses, a details panel with a single matching button for the selected course, Drop / Leave buttons on each row, forms in dialogs for adding courses, students and faculty, and a maximized window.
- **Day 9:** Login with a password. Students log in with their registration number and password, faculty and admin with their username and password. Passwords are stored as salted FNV-1a hashes, never as typed. The login page has a show-password option and fills both fields from the sample account. The admin gives every new student or faculty member a password and can set a new one for anyone who forgets theirs.
- **Day 10:** The admin Courses tab can search the catalogue by department or code (BST prefix search), like the student page, so admin can view and search courses as the spec's privileges table says.
