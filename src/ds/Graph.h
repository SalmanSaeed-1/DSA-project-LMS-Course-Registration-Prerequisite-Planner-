#ifndef GRAPH_H
#define GRAPH_H

// Directed graph of course prerequisites, stored as adjacency lists.
// There was no graph in the class files, so this is written from scratch
// using the project's own SinglyLinkedList and HashMap.
//
// Each vertex is a course. "CS102 needs CS101" is stored as an edge
// CS102 -> CS101. Every vertex keeps two adjacency lists:
//   prerequisites - the courses it needs        (used by the prerequisite tree,
//                                                 eligibility check, DFS)
//   dependents    - the courses that need it    (used by BFS for "impact of
//                                                 failing" and by Kahn's sort)
// Keeping both directions means neither question needs a scan of every vertex.
//
// Vertices live in a growing array (index 0, 1, 2, ...), and a HashMap turns a
// course code into its vertex index in O(1) on average.
//
// Graph algorithms (V = courses, E = prerequisite edges):
//   findPath            recursive DFS          is one course needed (directly or
//                                              not) before another?        O(V + E)
//   findCycle           recursive DFS, three   a loop of prerequisites     O(V + E)
//                       colours
//   topologicalSortDFS  DFS + linked-list      curriculum order            O(V + E)
//                       stack
//   dependentsBFS       BFS + circular queue   courses delayed when one    O(V + E)
//                                              is failed
// Kahn's algorithm (the other topological sort) is in the semester planner,
// because it also has to respect the credit limit of each semester.

#include <string>

#include "ds/CircularQueue.h"
#include "ds/HashMap.h"
#include "ds/LinkedStack.h"
#include "ds/SinglyLinkedList.h"

class Graph {
public:
    struct Vertex {
        std::string code;
        SinglyLinkedList<int> prerequisites;   // edges out: courses this one needs
        SinglyLinkedList<int> dependents;      // edges in: courses that need this one
    };

    // A course reached by BFS and how many prerequisite steps away it is.
    struct Reach {
        int vertex;
        int depth;   // 1 = needs the start course directly
    };

private:
    Vertex** vertices;   // array of pointers, so growing never copies a list
    int capacity;
    int vertexCount;
    int edgeCount;
    HashMap<std::string, int> indexByCode;

    void grow() {
        int newCapacity = capacity * 2;
        Vertex** bigger = new Vertex*[newCapacity];
        for (int i = 0; i < vertexCount; i++) {
            bigger[i] = vertices[i];
        }
        delete[] vertices;
        vertices = bigger;
        capacity = newCapacity;
    }

    // ---- Recursive DFS helpers --------------------------------------------

    // DFS along prerequisite edges from `at`, looking for `target`. On the way
    // back out of the recursion each vertex on the path is put at the head of
    // `path`, so the path ends up in order from the start to the target.
    bool pathVisit(int at, int target, bool* seen, SinglyLinkedList<int>& path) const {
        seen[at] = true;
        if (at == target) {
            path.insertAtHead(at);
            return true;
        }
        for (auto* node = vertices[at]->prerequisites.getHead(); node; node = node->next) {
            if (!seen[node->data] && pathVisit(node->data, target, seen, path)) {
                path.insertAtHead(at);
                return true;
            }
        }
        return false;
    }

    // Colours for cycle detection and the DFS topological sort.
    enum { WHITE = 0, GREY = 1, BLACK = 2 };   // not visited / on the current path / finished

    // DFS for a cycle. Meeting a GREY vertex means an edge back into the
    // current path, i.e. a loop. `parent` is used to rebuild that loop.
    bool cycleVisit(int at, int* colour, int* parent, SinglyLinkedList<int>& cycle) const {
        colour[at] = GREY;
        for (auto* node = vertices[at]->prerequisites.getHead(); node; node = node->next) {
            int next = node->data;
            if (colour[next] == WHITE) {
                parent[next] = at;
                if (cycleVisit(next, colour, parent, cycle)) {
                    return true;
                }
            } else if (colour[next] == GREY) {
                // Loop: next -> ... -> at -> next. Walk the parents back from `at`.
                cycle.insertAtHead(next);
                for (int v = at; v != next; v = parent[v]) {
                    cycle.insertAtHead(v);
                }
                cycle.insertAtHead(next);
                return true;
            }
        }
        colour[at] = BLACK;
        return false;
    }

    // DFS along dependent edges (prerequisite -> course). A course is pushed
    // on the stack only after every course that needs it has been pushed, so
    // popping the stack gives prerequisites before the courses that need them.
    bool topologicalVisit(int at, int* colour, LinkedStack<int>& finished) const {
        colour[at] = GREY;
        for (auto* node = vertices[at]->dependents.getHead(); node; node = node->next) {
            int next = node->data;
            if (colour[next] == GREY) {
                return false;   // a loop: no order exists
            }
            if (colour[next] == WHITE && !topologicalVisit(next, colour, finished)) {
                return false;
            }
        }
        colour[at] = BLACK;
        finished.push(at);
        return true;
    }

public:
    explicit Graph(int initialCapacity = 16)
        : vertices(nullptr),
          capacity(initialCapacity < 1 ? 1 : initialCapacity),
          vertexCount(0),
          edgeCount(0) {
        vertices = new Vertex*[capacity];
    }

    ~Graph() {
        clear();
        delete[] vertices;
    }

    // Remove every vertex and edge.
    void clear() {
        for (int i = 0; i < vertexCount; i++) {
            delete vertices[i];
        }
        vertexCount = 0;
        edgeCount = 0;
        indexByCode.clear();
    }

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    // Add a course. Returns its vertex index (the existing index if the course
    // is already in the graph).
    int addVertex(const std::string& code) {
        const int* existing = indexByCode.find(code);
        if (existing != nullptr) {
            return *existing;
        }
        if (vertexCount == capacity) {
            grow();
        }
        Vertex* vertex = new Vertex;
        vertex->code = code;
        vertices[vertexCount] = vertex;
        indexByCode.insert(code, vertexCount);
        return vertexCount++;
    }

    // Vertex index of a course code, or -1 if the course is not in the graph.
    int indexOf(const std::string& code) const {
        const int* index = indexByCode.find(code);
        return index == nullptr ? -1 : *index;
    }

    bool hasVertex(const std::string& code) const { return indexOf(code) != -1; }

    bool isValidIndex(int index) const { return index >= 0 && index < vertexCount; }

    const std::string& codeOf(int index) const { return vertices[index]->code; }

    // Record that `course` needs `prerequisite`. Returns false if either course
    // is missing, they are the same course, or the edge already exists.
    // Loops are not checked here: University::addPrerequisite uses findPath to
    // refuse an edge that would close a loop before calling this.
    bool addEdge(const std::string& course, const std::string& prerequisite) {
        int from = indexOf(course);
        int to = indexOf(prerequisite);
        if (from == -1 || to == -1 || from == to) {
            return false;
        }
        if (vertices[from]->prerequisites.contains(to)) {
            return false;
        }
        vertices[from]->prerequisites.insertAtTail(to);
        vertices[to]->dependents.insertAtTail(from);
        edgeCount++;
        return true;
    }

    // Remove "course needs prerequisite". Returns false if there is no such edge.
    bool removeEdge(const std::string& course, const std::string& prerequisite) {
        int from = indexOf(course);
        int to = indexOf(prerequisite);
        if (from == -1 || to == -1) {
            return false;
        }
        if (!vertices[from]->prerequisites.removeValue(to)) {
            return false;
        }
        vertices[to]->dependents.removeValue(from);
        edgeCount--;
        return true;
    }

    bool hasEdge(const std::string& course, const std::string& prerequisite) const {
        int from = indexOf(course);
        int to = indexOf(prerequisite);
        if (from == -1 || to == -1) {
            return false;
        }
        return vertices[from]->prerequisites.contains(to);
    }

    // Direct prerequisites of a course (vertex indexes).
    const SinglyLinkedList<int>& prerequisitesOf(int index) const {
        return vertices[index]->prerequisites;
    }

    // Courses that directly need this course (vertex indexes).
    const SinglyLinkedList<int>& dependentsOf(int index) const {
        return vertices[index]->dependents;
    }

    int getVertexCount() const { return vertexCount; }
    int getEdgeCount() const { return edgeCount; }

    // ---- Algorithms -------------------------------------------------------

    // Is `to` needed, directly or through other courses, before `from`?
    // If so, `path` holds the chain from `from` to `to` (both included),
    // each course needing the next. Recursive DFS, O(V + E).
    bool findPath(int from, int to, SinglyLinkedList<int>& path) const {
        path.clear();
        if (!isValidIndex(from) || !isValidIndex(to)) {
            return false;
        }
        bool* seen = new bool[vertexCount]();
        bool found = pathVisit(from, to, seen, path);
        delete[] seen;
        return found;
    }

    // Look for a loop of prerequisites (A needs B ... needs A). If one is
    // found, `cycle` holds it with the first course repeated at the end, e.g.
    // A, B, C, A. Recursive DFS with three colours, O(V + E).
    bool findCycle(SinglyLinkedList<int>& cycle) const {
        cycle.clear();
        int* colour = new int[vertexCount]();   // all WHITE
        int* parent = new int[vertexCount];
        bool found = false;
        for (int v = 0; v < vertexCount && !found; v++) {
            if (colour[v] == WHITE) {
                parent[v] = -1;
                found = cycleVisit(v, colour, parent, cycle);
            }
        }
        delete[] colour;
        delete[] parent;
        return found;
    }

    // Order of all courses where every course comes after its prerequisites.
    // DFS topological sort with a linked-list stack, O(V + E). Returns false
    // (and an empty order) if the graph has a loop.
    //
    // Courses are tried as DFS starting points from the last to the first, so
    // the first course ends up on top of the stack. Among the many valid
    // orders, this keeps the catalogue's own order wherever it already works.
    bool topologicalSortDFS(SinglyLinkedList<int>& order) const {
        order.clear();
        int* colour = new int[vertexCount]();
        LinkedStack<int> finished;
        bool ok = true;
        for (int v = vertexCount - 1; v >= 0 && ok; v--) {
            if (colour[v] == WHITE) {
                ok = topologicalVisit(v, colour, finished);
            }
        }
        delete[] colour;
        if (!ok) {
            return false;
        }
        int vertex;
        while (finished.pop(vertex)) {
            order.insertAtTail(vertex);
        }
        return true;
    }

    // Every course that needs `start`, directly or through other courses,
    // nearest first, with its distance in prerequisite steps. Breadth-first
    // search over the dependent edges with a circular-array queue, O(V + E).
    void dependentsBFS(int start, SinglyLinkedList<Reach>& reached) const {
        reached.clear();
        if (!isValidIndex(start)) {
            return;
        }
        bool* seen = new bool[vertexCount]();
        int* depth = new int[vertexCount]();
        CircularQueue<int> queue;
        seen[start] = true;
        queue.enqueue(start);

        int at;
        while (queue.dequeue(at)) {
            for (auto* node = vertices[at]->dependents.getHead(); node; node = node->next) {
                int next = node->data;
                if (!seen[next]) {
                    seen[next] = true;
                    depth[next] = depth[at] + 1;
                    reached.insertAtTail(Reach{next, depth[next]});
                    queue.enqueue(next);
                }
            }
        }
        delete[] seen;
        delete[] depth;
    }
};

#endif // GRAPH_H
