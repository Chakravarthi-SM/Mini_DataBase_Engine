
#include "db/bptree.hpp"
#include "db/database.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

// ============================================================
// Test Helpers
// ============================================================

void assertTrue(
    bool condition,
    const string& message
) {

    if (!condition) {

        throw runtime_error(
            "Test failed: " + message
        );
    }
}


void assertContains(
    const string& actual,
    const string& expected,
    const string& message
) {

    assertTrue(
        actual.find(expected) != string::npos,
        message + "\nExpected to find: " + expected +
        "\nActual output: " + actual
    );
}


void assertNotContains(
    const string& actual,
    const string& unexpected,
    const string& message
) {

    assertTrue(
        actual.find(unexpected) == string::npos,
        message + "\nUnexpected text: " + unexpected +
        "\nActual output: " + actual
    );
}


void assertNoError(
    const string& result,
    const string& message
) {

    assertNotContains(
        result,
        "Error:",
        message
    );
}


void removeDatabaseFiles(const string& path) {

    error_code error;

    filesystem::remove(path, error);

    error.clear();
    filesystem::remove(path + ".catalog", error);

    error.clear();
    filesystem::remove(path + ".catalog.tmp", error);
}


// ============================================================
// Test 1: CREATE TABLE and INSERT
// ============================================================

void testCreateTableAndInsert() {

    const string path = "test_insert.db";

    removeDatabaseFiles(path);

    {
        db::Database database(path);

        string result = database.execute(
            "CREATE TABLE students (id INT, name TEXT, age INT);"
        );

        assertNoError(
            result,
            "CREATE TABLE should succeed"
        );

        assertContains(
            result,
            "successfully",
            "CREATE TABLE confirmation"
        );

        result = database.execute(
            "INSERT INTO students VALUES (101, 'Rahul', 21);"
        );

        assertNoError(
            result,
            "INSERT should succeed"
        );

        assertContains(
            result,
            "successfully",
            "INSERT confirmation"
        );

        result = database.execute(
            "SELECT * FROM students;"
        );

        assertNoError(
            result,
            "SELECT should succeed"
        );

        assertContains(
            result,
            "Rahul",
            "SELECT should return inserted name"
        );

        assertContains(
            result,
            "101",
            "SELECT should return inserted ID"
        );

        assertContains(
            result,
            "21",
            "SELECT should return inserted age"
        );

        assertContains(
            result,
            "1 row(s) returned",
            "SELECT should return one row"
        );
    }

    removeDatabaseFiles(path);
}


// ============================================================
// Test 2: Multiple Records and Projection
// ============================================================

void testMultipleRecordsAndProjection() {

    const string path = "test_projection.db";

    removeDatabaseFiles(path);

    {
        db::Database database(path);

        string result = database.execute(
            "CREATE TABLE students (id INT, name TEXT, age INT);"
        );

        assertNoError(result, "CREATE TABLE");

        result = database.execute(
            "INSERT INTO students VALUES (101, 'Rahul', 21);"
        );

        assertNoError(result, "First INSERT");

        result = database.execute(
            "INSERT INTO students VALUES (102, 'Priya', 22);"
        );

        assertNoError(result, "Second INSERT");

        result = database.execute(
            "INSERT INTO students VALUES (103, 'Arjun', 20);"
        );

        assertNoError(result, "Third INSERT");

        result = database.execute(
            "SELECT name FROM students;"
        );

        assertNoError(result, "Projected SELECT");

        assertContains(result, "Rahul", "First student");
        assertContains(result, "Priya", "Second student");
        assertContains(result, "Arjun", "Third student");

        assertContains(
            result,
            "3 row(s) returned",
            "Projection should return three rows"
        );
    }

    removeDatabaseFiles(path);
}


// ============================================================
// Test 3: WHERE Condition
// ============================================================

void testWhereCondition() {

    const string path = "test_where.db";

    removeDatabaseFiles(path);

    {
        db::Database database(path);

        string result = database.execute(
            "CREATE TABLE students (id INT, name TEXT, age INT);"
        );

        assertNoError(result, "CREATE TABLE");

        database.execute(
            "INSERT INTO students VALUES (101, 'Rahul', 21);"
        );

        database.execute(
            "INSERT INTO students VALUES (102, 'Priya', 22);"
        );

        database.execute(
            "INSERT INTO students VALUES (103, 'Arjun', 20);"
        );

        result = database.execute(
            "SELECT * FROM students WHERE age > 20;"
        );

        assertNoError(
            result,
            "SELECT with WHERE should succeed"
        );

        assertContains(result, "Rahul", "Rahul should match");
        assertContains(result, "Priya", "Priya should match");

        assertNotContains(
            result,
            "Arjun",
            "Arjun should not match"
        );

        assertContains(
            result,
            "2 row(s) returned",
            "WHERE should return two rows"
        );
    }

    removeDatabaseFiles(path);
}


// ============================================================
// Test 4: UPDATE
// ============================================================

void testUpdate() {

    const string path = "test_update.db";

    removeDatabaseFiles(path);

    {
        db::Database database(path);

        string result = database.execute(
            "CREATE TABLE students (id INT, name TEXT, age INT);"
        );

        assertNoError(result, "CREATE TABLE");

        result = database.execute(
            "INSERT INTO students VALUES (101, 'Rahul', 21);"
        );

        assertNoError(result, "INSERT");

        result = database.execute(
            "UPDATE students SET age = 23 WHERE id = 101;"
        );

        assertNoError(
            result,
            "UPDATE should succeed"
        );

        assertContains(
            result,
            "1 row(s) updated",
            "UPDATE should affect one row"
        );

        result = database.execute(
            "SELECT age FROM students WHERE id = 101;"
        );

        assertNoError(
            result,
            "SELECT after UPDATE"
        );

        assertContains(
            result,
            "23",
            "Updated age should be 23"
        );

        assertNotContains(
            result,
            "21",
            "Old age should not remain"
        );
    }

    removeDatabaseFiles(path);
}


// ============================================================
// Test 5: DELETE
// ============================================================

void testDelete() {

    const string path = "test_delete.db";

    removeDatabaseFiles(path);

    {
        db::Database database(path);

        string result = database.execute(
            "CREATE TABLE students (id INT, name TEXT, age INT);"
        );

        assertNoError(result, "CREATE TABLE");

        database.execute(
            "INSERT INTO students VALUES (101, 'Rahul', 21);"
        );

        database.execute(
            "INSERT INTO students VALUES (102, 'Priya', 22);"
        );

        result = database.execute(
            "DELETE FROM students WHERE id = 101;"
        );

        assertNoError(
            result,
            "DELETE should succeed"
        );

        assertContains(
            result,
            "1 row(s) deleted",
            "DELETE should affect one row"
        );

        result = database.execute(
            "SELECT * FROM students;"
        );

        assertNoError(
            result,
            "SELECT after DELETE"
        );

        assertNotContains(
            result,
            "Rahul",
            "Deleted record should not appear"
        );

        assertContains(
            result,
            "Priya",
            "Non-deleted record should remain"
        );

        assertContains(
            result,
            "1 row(s) returned",
            "Only one row should remain"
        );
    }

    removeDatabaseFiles(path);
}


// ============================================================
// Test 6: Invalid SQL Operations
// ============================================================

void testInvalidOperations() {

    const string path = "test_invalid.db";

    removeDatabaseFiles(path);

    {
        db::Database database(path);

        string result = database.execute(
            "CREATE TABLE students (id INT, name TEXT);"
        );

        assertNoError(
            result,
            "Initial CREATE TABLE should succeed"
        );

        // Duplicate table creation.
        result = database.execute(
            "CREATE TABLE students (id INT);"
        );

        assertContains(
            result,
            "Error:",
            "Duplicate table creation should fail"
        );

        // Insert into a nonexistent table.
        result = database.execute(
            "INSERT INTO unknown VALUES (101, 'Rahul');"
        );

        assertContains(
            result,
            "Error:",
            "Insert into nonexistent table should fail"
        );

        // Select from a nonexistent table.
        result = database.execute(
            "SELECT * FROM unknown;"
        );

        assertContains(
            result,
            "Error:",
            "Select from nonexistent table should fail"
        );
    }

    removeDatabaseFiles(path);
}


// ============================================================
// Test 7: Persistence Across Restart
// ============================================================

void testPersistence() {

    const string path = "test_persistence.db";

    removeDatabaseFiles(path);

    {
        db::Database database(path);

        string result = database.execute(
            "CREATE TABLE students (id INT, name TEXT, age INT);"
        );

        assertNoError(result, "CREATE TABLE");

        result = database.execute(
            "INSERT INTO students VALUES (101, 'Rahul', 21);"
        );

        assertNoError(result, "INSERT");

        result = database.execute(
            "INSERT INTO students VALUES (102, 'Priya', 22);"
        );

        assertNoError(result, "Second INSERT");

        database.flush();
    }

    // Create a new Database object using the same files.
    {
        db::Database database(path);

        string result = database.execute(
            "SELECT * FROM students;"
        );

        assertNoError(
            result,
            "SELECT after database restart"
        );

        assertContains(
            result,
            "Rahul",
            "First record should survive restart"
        );

        assertContains(
            result,
            "Priya",
            "Second record should survive restart"
        );

        assertContains(
            result,
            "2 row(s) returned",
            "Both records should be restored"
        );
    }

    removeDatabaseFiles(path);
}


// ============================================================
// Test 8: B+ Tree Insertion and Search
// ============================================================

void testBPlusTreeInsertionAndSearch() {

    db::BPlusTree tree(4);

    assertTrue(
        tree.empty(),
        "New B+ Tree should be empty"
    );

    // Insert enough keys to trigger multiple splits.
    for (int64_t i = 1; i <= 100; ++i) {

        tree.insert(
            i,
            static_cast<db::RecordId>(i * 10)
        );
    }

    assertTrue(
        tree.size() == 100,
        "B+ Tree should contain 100 keys"
    );

    assertTrue(
        !tree.empty(),
        "B+ Tree should not be empty"
    );

    for (int64_t i = 1; i <= 100; ++i) {

        auto result = tree.search(i);

        assertTrue(
            result.has_value(),
            "Inserted key should be searchable"
        );

        assertTrue(
            result.value() ==
                static_cast<db::RecordId>(i * 10),
            "Search should return the correct record ID"
        );
    }

    assertTrue(
        !tree.search(101).has_value(),
        "Nonexistent key should not be found"
    );
}


// ============================================================
// Test 9: B+ Tree Duplicate Key
// ============================================================

void testBPlusTreeDuplicateKey() {

    db::BPlusTree tree(4);

    tree.insert(10, 100);
    tree.insert(20, 200);

    // Inserting the same key should update its record ID.
    tree.insert(10, 999);

    assertTrue(
        tree.size() == 2,
        "Duplicate insertion should not increase tree size"
    );

    auto result = tree.search(10);

    assertTrue(
        result.has_value() && result.value() == 999,
        "Duplicate insertion should update record ID"
    );
}


// ============================================================
// Test 10: B+ Tree Range Search
// ============================================================

void testBPlusTreeRangeSearch() {

    db::BPlusTree tree(4);

    for (int64_t i = 1; i <= 50; ++i) {

        tree.insert(
            i,
            static_cast<db::RecordId>(i * 100)
        );
    }

    vector<db::RecordId> result =
        tree.rangeSearch(10, 20);

    assertTrue(
        result.size() == 11,
        "Range search should return eleven records"
    );

    for (size_t i = 0; i < result.size(); ++i) {

        const db::RecordId expected =
            static_cast<db::RecordId>(
                (10 + static_cast<int64_t>(i)) * 100
            );

        assertTrue(
            result[i] == expected,
            "Range search should return records in sorted key order"
        );
    }

    result = tree.rangeSearch(30, 20);

    assertTrue(
        result.empty(),
        "Invalid range should return no records"
    );
}


// ============================================================
// Test 11: B+ Tree Deletion
// ============================================================

void testBPlusTreeDeletion() {

    db::BPlusTree tree(4);

    for (int64_t i = 1; i <= 50; ++i) {

        tree.insert(
            i,
            static_cast<db::RecordId>(i * 10)
        );
    }

    assertTrue(
        tree.remove(25),
        "Existing key should be removed"
    );

    assertTrue(
        !tree.contains(25),
        "Deleted key should not be found"
    );

    assertTrue(
        tree.size() == 49,
        "Tree size should decrease after deletion"
    );

    assertTrue(
        !tree.remove(25),
        "Removing the same key again should fail"
    );

    // Other keys should remain searchable.
    for (int64_t i = 1; i <= 50; ++i) {

        if (i == 25) {
            continue;
        }

        assertTrue(
            tree.contains(i),
            "Non-deleted keys should remain searchable"
        );
    }
}


// ============================================================
// Test 12: B+ Tree Clear
// ============================================================

void testBPlusTreeClear() {

    db::BPlusTree tree(4);

    for (int64_t i = 1; i <= 20; ++i) {
        tree.insert(i, static_cast<db::RecordId>(i));
    }

    tree.clear();

    assertTrue(
        tree.empty(),
        "Tree should be empty after clear"
    );

    assertTrue(
        tree.size() == 0,
        "Tree size should be zero after clear"
    );

    assertTrue(
        !tree.search(10).has_value(),
        "Search should fail after clear"
    );

    // Verify that insertion works after clearing.
    tree.insert(100, 1000);

    assertTrue(
        tree.search(100).has_value(),
        "Tree should support insertion after clear"
    );
}


// ============================================================
// Run Test
// ============================================================

void runTest(
    const string& testName,
    void (*testFunction)()
) {

    testFunction();

    cout << "[PASS] " << testName << '\n';
}

} // namespace


// ============================================================
// Main Test Runner
// ============================================================

int main() {

    try {

        cout << "========================================\n";
        cout << "       MiniDB Automated Test Suite      \n";
        cout << "========================================\n\n";

        runTest(
            "CREATE TABLE and INSERT",
            testCreateTableAndInsert
        );

        runTest(
            "Multiple Records and Projection",
            testMultipleRecordsAndProjection
        );

        runTest(
            "WHERE Condition",
            testWhereCondition
        );

        runTest(
            "UPDATE",
            testUpdate
        );

        runTest(
            "DELETE",
            testDelete
        );

        runTest(
            "Invalid SQL Operations",
            testInvalidOperations
        );

        runTest(
            "Persistence Across Restart",
            testPersistence
        );

        runTest(
            "B+ Tree Insertion and Search",
            testBPlusTreeInsertionAndSearch
        );

        runTest(
            "B+ Tree Duplicate Key",
            testBPlusTreeDuplicateKey
        );

        runTest(
            "B+ Tree Range Search",
            testBPlusTreeRangeSearch
        );

        runTest(
            "B+ Tree Deletion",
            testBPlusTreeDeletion
        );

        runTest(
            "B+ Tree Clear",
            testBPlusTreeClear
        );

        cout << "\n========================================\n";
        cout << "       ALL TESTS PASSED SUCCESSFULLY    \n";
        cout << "========================================\n";

        return 0;
    }
    catch (const exception& error) {

        cerr << "\n[FAILED] " << error.what() << '\n';

        return 1;
    }
}
