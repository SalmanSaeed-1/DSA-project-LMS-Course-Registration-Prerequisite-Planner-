// Tests for the prerequisite graph.

#include <string>

#include "TestUtil.h"
#include "ds/Graph.h"
#include "ds/SinglyLinkedList.h"

// Turn a list of vertex indexes into "CODE,CODE,...".
static std::string codesOf(const Graph& graph, const SinglyLinkedList<int>& list) {
    std::string out;
    for (auto* node = list.getHead(); node != nullptr; node = node->next) {
        if (!out.empty()) out += ",";
        out += graph.codeOf(node->data);
    }
    return out;
}

static void testGraphVertices() {
    std::cout << "Graph vertices\n";
    Graph graph;
    CHECK(graph.getVertexCount() == 0);
    CHECK(graph.indexOf("CS101") == -1);

    CHECK(graph.addVertex("CS101") == 0);
    CHECK(graph.addVertex("CS102") == 1);
    CHECK(graph.addVertex("CS101") == 0);   // already there: same index
    CHECK(graph.getVertexCount() == 2);
    CHECK(graph.hasVertex("CS102"));
    CHECK(graph.codeOf(1) == "CS102");
    CHECK(graph.isValidIndex(1) && !graph.isValidIndex(2) && !graph.isValidIndex(-1));

    // The vertex array grows past its starting capacity.
    Graph small(2);
    for (int i = 0; i < 40; i++) {
        small.addVertex("C" + std::to_string(i));
    }
    CHECK(small.getVertexCount() == 40);
    bool allIndexed = true;
    for (int i = 0; i < 40; i++) {
        if (small.indexOf("C" + std::to_string(i)) != i) allIndexed = false;
    }
    CHECK(allIndexed);
}

static void testGraphEdges() {
    std::cout << "Graph edges\n";
    // CS101 -> CS102 -> CS201, and AI201 needs both CS102 and MT101.
    Graph graph;
    graph.addVertex("CS101");
    graph.addVertex("CS102");
    graph.addVertex("CS201");
    graph.addVertex("MT101");
    graph.addVertex("AI201");

    CHECK(graph.addEdge("CS102", "CS101"));
    CHECK(graph.addEdge("CS201", "CS102"));
    CHECK(graph.addEdge("AI201", "CS102"));
    CHECK(graph.addEdge("AI201", "MT101"));
    CHECK(graph.getEdgeCount() == 4);

    // Refused: duplicate edge, self-loop, unknown course.
    CHECK(!graph.addEdge("CS102", "CS101"));
    CHECK(!graph.addEdge("CS101", "CS101"));
    CHECK(!graph.addEdge("CS999", "CS101"));
    CHECK(!graph.addEdge("CS101", "CS999"));
    CHECK(graph.getEdgeCount() == 4);

    CHECK(graph.hasEdge("AI201", "MT101"));
    CHECK(!graph.hasEdge("MT101", "AI201"));   // edges have a direction

    // Both adjacency lists are filled in.
    CHECK(codesOf(graph, graph.prerequisitesOf(graph.indexOf("AI201"))) == "CS102,MT101");
    CHECK(codesOf(graph, graph.dependentsOf(graph.indexOf("CS102"))) == "CS201,AI201");
    CHECK(codesOf(graph, graph.dependentsOf(graph.indexOf("CS101"))) == "CS102");
    CHECK(graph.prerequisitesOf(graph.indexOf("CS101")).isEmpty());

    // Removing an edge updates both lists.
    CHECK(graph.removeEdge("AI201", "CS102"));
    CHECK(!graph.removeEdge("AI201", "CS102"));
    CHECK(codesOf(graph, graph.prerequisitesOf(graph.indexOf("AI201"))) == "MT101");
    CHECK(codesOf(graph, graph.dependentsOf(graph.indexOf("CS102"))) == "CS201");
    CHECK(graph.getEdgeCount() == 3);
}

void runGraphTests() {
    testGraphVertices();
    testGraphEdges();
}
