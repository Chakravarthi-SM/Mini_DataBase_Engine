
#include "db/bptree.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

void assertTrue(bool condition, const string& message) {
    if (!condition) {
        throw runtime_error("Test failed: " + message);
    }
}

// ------------------------------------------------------------
// Test 1: Empty tree
// ------------------------------------------------------------

void testEmptyTree() {

    db::BPlusTree tree(4);

    assertTrue(tree.empty(), "New tree should be empty");
    assertTrue(tree.size() == 0, "Initial size should be zero");
    assertTrue(!tree.search(10).has_value(),
               "Search in empty tree should return nothing");

    cout << "[PASS] Empty Tree\n";
}

// ------------------------------------------------------------
// Test 2: Insertion and search
// ------------------------------------------------------------

void testInsertionAndSearch() {

    db::BPlusTree tree(4);

    tree.insert(10, 100);
    tree.insert(20, 200);
    tree.insert(30, 300);
    tree.insert(40, 400);

    assertTrue(tree.size() == 4, "Tree size should be 4");

    assertTrue(tree.search(10) == 100, "Search key 10");
    assertTrue(tree.search(20) == 200, "Search key 20");
    assertTrue(tree.search(30) == 300, "Search key 30");
    assertTrue(tree.search(40) == 400, "Search key 40");

    assertTrue(!tree.search(99).has_value(),
               "Missing key should return nothing");

    cout << "[PASS] Insertion and Search\n";
}

// ------------------------------------------------------------
// Test 3: Duplicate keys
// ------------------------------------------------------------

void testDuplicateKeys() {

    db::BPlusTree tree(4);

    tree.insert(10, 100);
    tree.insert(10, 999);

    assertTrue(tree.size() == 1,
               "Duplicate key should not increase tree size");

    assertTrue(tree.search(10) == 999,
               "Duplicate insertion should update record ID");

    cout << "[PASS] Duplicate Keys\n";
}

// ------------------------------------------------------------
// Test 4: Range search
// ------------------------------------------------------------

// Test 4: Range search
void testRangeSearch() {
    db::BPlusTree tree(4);

    for (int i = 1; i <= 10; ++i) {
        tree.insert(i * 10, i * 100);
    }

    vector<db::RecordId> result = tree.rangeSearch(30, 70);

    vector<db::RecordId> expected = {
        300, 400, 500, 600, 700
    };

    assertTrue(result == expected,
               "Range search should return correct records");

    assertTrue(tree.rangeSearch(110, 200).empty(),
               "Range outside stored keys should be empty");

    assertTrue(tree.rangeSearch(80, 20).empty(),
               "Invalid range should return empty result");

    cout << "[PASS] Range Search\n";
}

// ------------------------------------------------------------
// Test 5: Deletion
// ------------------------------------------------------------

void testDeletion() {

    db::BPlusTree tree(4);

    for (int i = 1; i <= 10; ++i) {
        tree.insert(i, i * 100);
    }

    assertTrue(tree.remove(5),
               "Existing key should be deleted");

    assertTrue(!tree.contains(5),
               "Deleted key should not exist");

    assertTrue(tree.size() == 9,
               "Tree size should decrease after deletion");

    assertTrue(!tree.remove(50),
               "Deleting missing key should return false");

    assertTrue(tree.contains(4),
               "Other keys should remain available");

    cout << "[PASS] Deletion\n";
}

// ------------------------------------------------------------
// Test 6: Tree clear
// ------------------------------------------------------------

void testClear() {

    db::BPlusTree tree(4);

    for (int i = 1; i <= 20; ++i) {
        tree.insert(i, i * 10);
    }

    tree.clear();

    assertTrue(tree.empty(),
               "Tree should be empty after clear");

    assertTrue(tree.size() == 0,
               "Tree size should be zero after clear");

    assertTrue(!tree.search(10).has_value(),
               "Search after clear should return nothing");

    cout << "[PASS] Clear Tree\n";
}

// ------------------------------------------------------------
// Test 7: Large insertion and search
// ------------------------------------------------------------

void testLargeDataset() {

    db::BPlusTree tree(4);

    const int count = 1000;

    // Insert keys in ascending order.
    for (int i = 1; i <= count; ++i) {
        tree.insert(i, i * 10);
    }

    assertTrue(tree.size() == count,
               "Large dataset size should be correct");

    // Verify every key.
    for (int i = 1; i <= count; ++i) {

        auto result = tree.search(i);

        assertTrue(
            result.has_value() && *result == static_cast<db::RecordId>(i * 10),
            "Large dataset search failed"
        );
    }

    cout << "[PASS] Large Dataset Insertion and Search\n";
}

// ------------------------------------------------------------
// Test 8: Reverse-order insertion
// ------------------------------------------------------------

void testReverseInsertion() {

    db::BPlusTree tree(4);

    for (int i = 100; i >= 1; --i) {
        tree.insert(i, i * 10);
    }

    assertTrue(tree.size() == 100,
               "Reverse insertion size should be correct");

    for (int i = 1; i <= 100; ++i) {

        auto result = tree.search(i);

        assertTrue(
            result.has_value() && *result == static_cast<db::RecordId>(i * 10),
            "Reverse insertion search failed"
        );
    }

    cout << "[PASS] Reverse-order Insertion\n";
}

} // namespace

int main() {

    try {

        cout << "\nRunning B+ Tree Tests...\n\n";

        testEmptyTree();
        testInsertionAndSearch();
        testDuplicateKeys();
        testRangeSearch();
        testDeletion();
        testClear();
        testLargeDataset();
        testReverseInsertion();

        cout << "\nAll B+ Tree tests passed!\n";

    }
    catch (const exception& e) {

        cerr << "\n" << e.what() << '\n';

        return 1;
    }

    return 0;
}
