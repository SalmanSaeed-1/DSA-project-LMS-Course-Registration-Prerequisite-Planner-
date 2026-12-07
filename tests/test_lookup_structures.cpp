// Tests for the lookup structures: hash map and binary search tree.

#include <string>

#include "TestUtil.h"
#include "ds/BST.h"
#include "ds/HashMap.h"
#include "ds/SinglyLinkedList.h"

static void testHashMapBasics() {
    std::cout << "HashMap\n";
    HashMap<std::string, int> credits;
    CHECK(credits.isEmpty());
    CHECK(credits.find("CS101") == nullptr);
    CHECK(!credits.remove("CS101"));

    CHECK(credits.insert("CS101", 3));
    CHECK(credits.insert("AI201", 4));
    CHECK(credits.size() == 2);

    int* value = credits.find("AI201");
    CHECK(value != nullptr && *value == 4);

    // Inserting an existing key updates it instead of adding a second entry.
    CHECK(!credits.insert("CS101", 2));
    CHECK(credits.size() == 2);
    CHECK(*credits.find("CS101") == 2);

    // The pointer from find() can be used to change the stored value.
    *credits.find("CS101") = 3;
    CHECK(*credits.find("CS101") == 3);

    CHECK(credits.remove("CS101"));
    CHECK(!credits.contains("CS101"));
    CHECK(credits.contains("AI201"));
    CHECK(credits.size() == 1);

    credits.clear();
    CHECK(credits.isEmpty() && !credits.contains("AI201"));
}

static void testHashMapChaining() {
    std::cout << "HashMap chaining\n";
    // With 16 buckets and hashOf(int) = key, the keys 1, 17 and 33 all land
    // in bucket 1, so they share one chain (33 -> 17 -> 1, newest first).
    HashMap<int, std::string> map(16);
    map.insert(1, "one");
    map.insert(17, "seventeen");
    map.insert(33, "thirty-three");
    CHECK(map.bucketCount() == 16);
    CHECK(map.longestChain() == 3);
    CHECK(map.getBucket(1) != nullptr && map.getBucket(1)->key == 33);

    // Remove from the middle, the head and the end of the chain.
    CHECK(map.remove(17));
    CHECK(map.contains(1) && map.contains(33));
    CHECK(map.remove(33));
    CHECK(map.getBucket(1)->key == 1);
    CHECK(map.remove(1));
    CHECK(map.getBucket(1) == nullptr);
    CHECK(map.isEmpty());
}

static void testHashMapRehash() {
    std::cout << "HashMap rehash\n";
    HashMap<std::string, int> students(4);
    const int total = 1000;
    for (int i = 0; i < total; i++) {
        students.insert("2023" + std::to_string(1000 + i), i);
    }
    CHECK(students.size() == total);
    CHECK(students.bucketCount() > 4);                      // the table grew
    CHECK(students.size() * 4 <= students.bucketCount() * 3);   // load factor <= 0.75
    CHECK(students.longestChain() <= 8);                    // keys are spread out

    bool allFound = true;
    for (int i = 0; i < total; i++) {
        const int* value = students.find("2023" + std::to_string(1000 + i));
        if (value == nullptr || *value != i) allFound = false;
    }
    CHECK(allFound);

    // forEach visits every entry exactly once.
    int visited = 0;
    long sum = 0;
    students.forEach([&](const std::string&, int value) {
        visited++;
        sum += value;
    });
    CHECK(visited == total);
    CHECK(sum == static_cast<long>(total) * (total - 1) / 2);
}

static void testBSTClassExample() {
    std::cout << "BST\n";
    BST<int, int> tree;
    CHECK(tree.isEmpty() && tree.height() == 0);

    // Same tree as main() in tree-bst-HUAWEI.cpp (value = key here).
    int keys[] = {50, 30, 70, 20, 40, 60, 80};
    for (int key : keys) {
        CHECK(tree.insert(key, key));
    }
    CHECK(tree.size() == 7);
    CHECK(tree.height() == 3);

    SinglyLinkedList<int> in, pre, post;
    tree.inOrder(in);
    tree.preOrder(pre);
    tree.postOrder(post);
    CHECK(walkForward(in.getHead()) == "20,30,40,50,60,70,80");
    CHECK(walkForward(pre.getHead()) == "50,30,20,40,70,60,80");
    CHECK(walkForward(post.getHead()) == "20,40,30,60,80,70,50");

    // Duplicates are refused.
    CHECK(!tree.insert(40, 40));
    CHECK(tree.size() == 7);

    // Delete the root (two children): successor 60 takes its place.
    CHECK(tree.remove(50));
    SinglyLinkedList<int> afterRoot, afterRootPre;
    tree.inOrder(afterRoot);
    tree.preOrder(afterRootPre);
    CHECK(walkForward(afterRoot.getHead()) == "20,30,40,60,70,80");
    CHECK(walkForward(afterRootPre.getHead()) == "60,30,20,40,70,80");

    // Delete a leaf and a node with one child.
    CHECK(tree.remove(20));
    CHECK(tree.remove(70));   // 70 now has only the right child 80
    CHECK(!tree.remove(999));
    SinglyLinkedList<int> remaining;
    tree.inOrder(remaining);
    CHECK(walkForward(remaining.getHead()) == "30,40,60,80");
    CHECK(tree.size() == 4);

    CHECK(tree.find(60) != nullptr && *tree.find(60) == 60);
    CHECK(tree.find(70) == nullptr);

    tree.clear();
    CHECK(tree.isEmpty() && tree.size() == 0);
}

static void testBSTCatalogue() {
    std::cout << "BST catalogue search\n";
    // Course catalogue: code -> course title.
    BST<std::string, std::string> catalogue;
    const char* codes[] = {"CS101", "AI201", "CS102", "AI101", "MT101", "AI301", "CS201", "EE101"};
    for (const char* code : codes) {
        catalogue.insert(code, code);
    }

    SinglyLinkedList<std::string> all;
    catalogue.inOrder(all);
    CHECK(walkForward(all.getHead()) == "AI101,AI201,AI301,CS101,CS102,CS201,EE101,MT101");

    SinglyLinkedList<std::string> ai;
    catalogue.prefixSearch("AI", ai);
    CHECK(walkForward(ai.getHead()) == "AI101,AI201,AI301");

    SinglyLinkedList<std::string> cs1;
    catalogue.prefixSearch("CS1", cs1);
    CHECK(walkForward(cs1.getHead()) == "CS101,CS102");

    SinglyLinkedList<std::string> none;
    catalogue.prefixSearch("ZZ", none);
    CHECK(none.isEmpty());

    SinglyLinkedList<std::string> everything;
    catalogue.prefixSearch("", everything);
    CHECK(everything.size() == 8);

    std::string* found = catalogue.find("MT101");
    CHECK(found != nullptr && *found == "MT101");
}

void runLookupStructureTests() {
    testHashMapBasics();
    testHashMapChaining();
    testHashMapRehash();
    testBSTClassExample();
    testBSTCatalogue();
}
