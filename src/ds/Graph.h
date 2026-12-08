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
// The graph algorithms (cycle detection, topological sorts, BFS) are added on
// top of this in the planner step.

#include <string>

#include "ds/HashMap.h"
#include "ds/SinglyLinkedList.h"

class Graph {
public:
    struct Vertex {
        std::string code;
        SinglyLinkedList<int> prerequisites;   // edges out: courses this one needs
        SinglyLinkedList<int> dependents;      // edges in: courses that need this one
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
    // (Cycle checking is done by the planner before calling this.)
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
};

#endif // GRAPH_H
