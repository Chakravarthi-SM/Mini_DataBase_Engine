
#include "db/database.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

// ============================================================
// Helper Functions
// ============================================================

void assertTrue(bool condition, const string& message) {
    if (!condition) {
        throw runtime_error("Test failed: " + message);
    }
}

void assertNoError(const string& result, const string& message) {
    assertTrue(
        result.find("Error:") == string::npos,
        message + "\nActual output: " + result
    );
}

void assertContains(
    const string& result,
    const string& expected,
    const string& message
) {
    assertTrue(
        result.find(expected) != string::npos,
        message + "\nActual output: " + result
    );
}

void removeDatabaseFiles(const string& path) {
    error_code error;

    filesystem::remove(path, error);
    filesystem::remove(path + ".catalog", error);
    filesystem::remove(path + ".catalog.tmp", error);
}

// ============================================================
// Test 1: Insert 1,000 Records
// ============================================================

void testInsert1000Records() {
    const string path = "stress_1000.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path, 8);

        assertNoError(
            database.execute(
                "CREATE TABLE records (id INT, name TEXT, score INT);"
            ),
            "Create records table"
        );

        for (int i = 1; i <= 1000; ++i) {
            string sql =
                "INSERT INTO records VALUES (" +
                to_string(i) + ", 'User" +
                to_string(i) + "', " +
                to_string(i * 10) + ");";

            assertNoError(
                database.execute(sql),
                "Insert record " + to_string(i)
            );
        }

        string result = database.execute(
            "SELECT * FROM records;"
        );

        assertNoError(result, "Select after 1000 inserts");

        assertContains(
            result,
            "1000 row(s) returned",
            "Exactly 1000 records should exist"
        );

        assertContains(result, "User1", "First record should exist");
        assertContains(result, "User1000", "Last record should exist");

        database.flush();
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 2: Insert 10,000 Records
// ============================================================

void testInsert10000Records() {
    const string path = "stress_10000.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path, 16);

        assertNoError(
            database.execute(
                "CREATE TABLE records (id INT, name TEXT);"
            ),
            "Create records table"
        );

        for (int i = 1; i <= 10000; ++i) {
            string sql =
                "INSERT INTO records VALUES (" +
                to_string(i) + ", 'Record" +
                to_string(i) + "');";

            assertNoError(
                database.execute(sql),
                "Insert record " + to_string(i)
            );
        }

        string result = database.execute(
            "SELECT * FROM records;"
        );

        assertNoError(result, "Select after 10000 inserts");

        assertContains(
            result,
            "10000 row(s) returned",
            "Exactly 10000 records should exist"
        );

        database.flush();
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 3: Read Records from Different Positions
// ============================================================

void testReadDifferentPositions() {
    const string path = "stress_read.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path);

        assertNoError(
            database.execute(
                "CREATE TABLE records (id INT, name TEXT);"
            ),
            "Create records table"
        );

        for (int i = 1; i <= 100; ++i) {
            assertNoError(
                database.execute(
                    "INSERT INTO records VALUES (" +
                    to_string(i) + ", 'User" +
                    to_string(i) + "');"
                ),
                "Insert record " + to_string(i)
            );
        }

        const vector<int> ids = {1, 25, 50, 75, 100};

        for (int id : ids) {
            string result = database.execute(
                "SELECT * FROM records WHERE id = " +
                to_string(id) + ";"
            );

            assertNoError(
                result,
                "Read record " + to_string(id)
            );

            assertContains(
                result,
                "User" + to_string(id),
                "Correct record should be returned"
            );

            assertContains(
                result,
                "1 row(s) returned",
                "One matching record should be returned"
            );
        }
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 4: Repeated UPDATE Operations
// ============================================================

void testRepeatedUpdates() {
    const string path = "stress_update.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path);

        assertNoError(
            database.execute(
                "CREATE TABLE employees (id INT, salary INT);"
            ),
            "Create employees table"
        );

        assertNoError(
            database.execute(
                "INSERT INTO employees VALUES (101, 10000);"
            ),
            "Insert initial employee"
        );

        // Perform 50 consecutive updates.
        for (int i = 1; i <= 50; ++i) {
            int newSalary = 10000 + (i * 100);

            string result = database.execute(
                "UPDATE employees SET salary = " +
                to_string(newSalary) +
                " WHERE id = 101;"
            );

            assertNoError(
                result,
                "Update employee at iteration " + to_string(i)
            );
        }

        // Verify the final salary.
        string result = database.execute(
            "SELECT * FROM employees WHERE id = 101;"
        );

        assertNoError(
            result,
            "Select updated employee"
        );

        assertContains(
            result,
            "15000",
            "Final salary should be 15000"
        );

        assertContains(
            result,
            "1 row(s) returned",
            "Exactly one employee should be returned"
        );

        database.flush();
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 5: Repeated DELETE Operations
// ============================================================

void testRepeatedDeletes() {
    const string path = "stress_delete.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path);

        assertNoError(
            database.execute(
                "CREATE TABLE records (id INT, name TEXT);"
            ),
            "Create records table"
        );

        // Insert 100 records with uniquely identifiable names.
        for (int i = 1; i <= 100; ++i) {
            string sql =
                "INSERT INTO records VALUES (" +
                to_string(i) + ", 'User_" +
                to_string(i) + "_END');";

            assertNoError(
                database.execute(sql),
                "Insert record " + to_string(i)
            );
        }

        // Delete the first 50 records.
        for (int i = 1; i <= 50; ++i) {
            string result = database.execute(
                "DELETE FROM records WHERE id = " +
                to_string(i) + ";"
            );

            assertNoError(
                result,
                "Delete record " + to_string(i)
            );
        }

        string result = database.execute(
            "SELECT * FROM records;"
        );

        assertNoError(
            result,
            "Select after deletes"
        );

        assertContains(
            result,
            "50 row(s) returned",
            "Exactly 50 records should remain"
        );

        assertTrue(
            result.find("User_1_END") == string::npos,
            "Deleted User 1 should not appear"
        );

        assertTrue(
            result.find("User_50_END") == string::npos,
            "Deleted User 50 should not appear"
        );

        assertContains(
            result,
            "User_51_END",
            "User 51 should remain"
        );

        assertContains(
            result,
            "User_100_END",
            "User 100 should remain"
        );

        database.flush();
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 6: Empty String Values
// ============================================================

void testEmptyStrings() {
    const string path = "stress_empty.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path);

        assertNoError(
            database.execute(
                "CREATE TABLE records (id INT, name TEXT);"
            ),
            "Create records table"
        );

        assertNoError(
            database.execute(
                "INSERT INTO records VALUES (1, '');"
            ),
            "Insert empty string"
        );

        string result = database.execute(
            "SELECT * FROM records;"
        );

        assertNoError(
            result,
            "Select empty string record"
        );

        assertContains(
            result,
            "1 row(s) returned",
            "Empty string record should exist"
        );
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 7: Long String Values
// ============================================================

void testLongStrings() {
    const string path = "stress_long_string.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path);

        assertNoError(
            database.execute(
                "CREATE TABLE records (id INT, description TEXT);"
            ),
            "Create records table"
        );

        const string longText(1000, 'A');

        assertNoError(
            database.execute(
                "INSERT INTO records VALUES (1, '" +
                longText + "');"
            ),
            "Insert long string"
        );

        string result = database.execute(
            "SELECT * FROM records;"
        );

        assertNoError(
            result,
            "Select long string"
        );

        assertContains(
            result,
            longText,
            "Long string should be preserved"
        );
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 8: Multiple Database Reopen Cycles
// ============================================================

void testRepeatedReopen() {
    const string path = "stress_reopen.db";
    removeDatabaseFiles(path);

    for (int cycle = 1; cycle <= 5; ++cycle) {
        db::Database database(path);

        if (cycle == 1) {
            assertNoError(
                database.execute(
                    "CREATE TABLE records (id INT, name TEXT);"
                ),
                "Create table in first cycle"
            );
        }

        string result = database.execute(
            "INSERT INTO records VALUES (" +
            to_string(cycle) + ", 'Cycle" +
            to_string(cycle) + "');"
        );

        assertNoError(
            result,
            "Insert during reopen cycle " + to_string(cycle)
        );

        database.flush();
    }

    {
        db::Database database(path);

        string result = database.execute(
            "SELECT * FROM records;"
        );

        assertNoError(
            result,
            "Select after reopen cycles"
        );

        assertContains(
            result,
            "5 row(s) returned",
            "All five records should persist"
        );

        for (int i = 1; i <= 5; ++i) {
            assertContains(
                result,
                "Cycle" + to_string(i),
                "Record from cycle " + to_string(i) +
                " should persist"
            );
        }
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 9: Persistence of a Large Dataset
// ============================================================

void testLargeDatasetPersistence() {
    const string path = "stress_persistence.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path, 8);

        assertNoError(
            database.execute(
                "CREATE TABLE records (id INT, name TEXT);"
            ),
            "Create records table"
        );

        for (int i = 1; i <= 1000; ++i) {
            assertNoError(
                database.execute(
                    "INSERT INTO records VALUES (" +
                    to_string(i) + ", 'Persistent" +
                    to_string(i) + "');"
                ),
                "Insert persistent record " + to_string(i)
            );
        }

        database.flush();
    }

    {
        db::Database database(path, 8);

        string result = database.execute(
            "SELECT * FROM records;"
        );

        assertNoError(
            result,
            "Select after large restart"
        );

        assertContains(
            result,
            "1000 row(s) returned",
            "All 1000 records should persist"
        );

        assertContains(
            result,
            "Persistent500",
            "Middle record should persist"
        );

        assertContains(
            result,
            "Persistent1000",
            "Last record should persist"
        );
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 10: Repeated Operations with a Small Buffer Pool
// ============================================================

void testSmallBufferPool() {
    const string path = "stress_small_pool.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path, 3);

        assertNoError(
            database.execute(
                "CREATE TABLE records (id INT, name TEXT);"
            ),
            "Create records table"
        );

        for (int i = 1; i <= 500; ++i) {
            assertNoError(
                database.execute(
                    "INSERT INTO records VALUES (" +
                    to_string(i) + ", 'Pool" +
                    to_string(i) + "');"
                ),
                "Insert with small buffer pool"
            );
        }

        string result = database.execute(
            "SELECT * FROM records;"
        );

        assertNoError(
            result,
            "Select with small buffer pool"
        );

        assertContains(
            result,
            "500 row(s) returned",
            "All records should be accessible"
        );

        database.flush();
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 11: Invalid SQL Statements
// ============================================================

void testInvalidSQL() {
    const string path = "stress_invalid_sql.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path);

        assertNoError(
            database.execute(
                "CREATE TABLE records (id INT, name TEXT);"
            ),
            "Create records table"
        );

        const vector<string> invalidQueries = {
            "INSERT INTO records VALUES (1);",
            "SELECT * FROM missing_table;",
            "DELETE FROM missing_table WHERE id = 1;",
            "UPDATE missing_table SET id = 2;"
        };

        for (const string& sql : invalidQueries) {
            string result = database.execute(sql);

            assertContains(
                result,
                "Error:",
                "Invalid SQL should return an error: " + sql
            );
        }

        // Verify that valid SQL still works.
        string result = database.execute(
            "INSERT INTO records VALUES (1, 'Valid');"
        );

        assertNoError(
            result,
            "Valid SQL should work after invalid statements"
        );
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test 12: Mixed INSERT, UPDATE and DELETE Operations
// ============================================================

void testMixedOperations() {
    const string path = "stress_mixed.db";
    removeDatabaseFiles(path);

    {
        db::Database database(path, 4);

        assertNoError(
            database.execute(
                "CREATE TABLE records (id INT, name TEXT, score INT);"
            ),
            "Create records table"
        );

        // Step 1: Insert 200 records.
        for (int i = 1; i <= 200; ++i) {
            string sql =
                "INSERT INTO records VALUES (" +
                to_string(i) + ", 'User_" +
                to_string(i) + "_END', " +
                to_string(i * 10) + ");";

            assertNoError(
                database.execute(sql),
                "Insert record " + to_string(i)
            );
        }

        // Step 2: Delete all records with odd IDs.
        for (int i = 1; i <= 200; i += 2) {
            string sql =
                "DELETE FROM records WHERE id = " +
                to_string(i) + ";";

            assertNoError(
                database.execute(sql),
                "Delete odd ID " + to_string(i)
            );
        }

        // Step 3: Update all records with even IDs.
        for (int i = 2; i <= 200; i += 2) {
            string sql =
                "UPDATE records SET score = 999 WHERE id = " +
                to_string(i) + ";";

            assertNoError(
                database.execute(sql),
                "Update even ID " + to_string(i)
            );
        }

        // Step 4: Verify the final records.
        string result = database.execute(
            "SELECT * FROM records;"
        );

        assertNoError(
            result,
            "Final mixed-operation SELECT"
        );

        assertContains(
            result,
            "100 row(s) returned",
            "Exactly 100 even-ID records should remain"
        );

        assertContains(
            result,
            "999",
            "Updated score should be present"
        );

        assertContains(
            result,
            "User_100_END",
            "User 100 should remain"
        );

        assertTrue(
            result.find("User_1_END") == string::npos,
            "Deleted User 1 should not appear"
        );

        assertTrue(
            result.find("User_199_END") == string::npos,
            "Deleted User 199 should not appear"
        );

        database.flush();
    }

    removeDatabaseFiles(path);
}

// ============================================================
// Test Runner
// ============================================================

void runTest(const string& name, void (*testFunction)()) {
    testFunction();
    cout << "[PASS] " << name << '\n';
}

} // namespace

// ============================================================
// Main Function
// ============================================================

int main() {
    try {
        cout << "========================================\n";
        cout << "        MiniDB Stress Test Suite        \n";
        cout << "========================================\n\n";

        runTest("Insert 1,000 records", testInsert1000Records);

        runTest("Insert 10,000 records", testInsert10000Records);

        runTest(
            "Read different record positions",
            testReadDifferentPositions
        );

        runTest(
            "Repeated UPDATE operations",
            testRepeatedUpdates
        );

        runTest(
            "Repeated DELETE operations",
            testRepeatedDeletes
        );

        runTest(
            "Empty string values",
            testEmptyStrings
        );

        runTest(
            "Long string values",
            testLongStrings
        );

        runTest(
            "Multiple database reopen cycles",
            testRepeatedReopen
        );

        runTest(
            "Large dataset persistence",
            testLargeDatasetPersistence
        );

        runTest(
            "Small buffer pool stress",
            testSmallBufferPool
        );

        runTest(
            "Invalid SQL statements",
            testInvalidSQL
        );

        runTest(
            "Mixed INSERT/UPDATE/DELETE operations",
            testMixedOperations
        );

        cout << "\n========================================\n";
        cout << "       ALL STRESS TESTS PASSED          \n";
        cout << "========================================\n";

        return 0;
    }
    catch (const exception& error) {
        cerr << "\n[FAILED] " << error.what() << '\n';
        return 1;
    }
}
