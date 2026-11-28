
#include "db/storage.hpp"

#include <filesystem>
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

filesystem::path getTestPath(const string& name) {
    return filesystem::temp_directory_path() /
           ("minidb_storage_" + name + ".db");
}

db::Row makeRow(
    int64_t id,
    double salary,
    bool active,
    const string& name
) {
    return db::Row{{
        id,
        salary,
        active,
        name
    }};
}

bool rowsEqual(const db::Row& first, const db::Row& second) {
    return first.values == second.values;
}

// Test 1: Storage Manager initialization
void testInitialization() {
    auto path = getTestPath("test1");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string(), 4);

        assertTrue(storage.getDiskManager().getPageCount() == 0,
                   "Initial database should have zero pages");

        assertTrue(storage.getBufferPoolManager().getPoolSize() == 4,
                   "Buffer pool size should be 4");
    }

    filesystem::remove(path);
    cout << "[PASS] Storage Manager Initialization\n";
}

// Test 2: Insert a record
void testInsertRecord() {
    auto path = getTestPath("test2");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string());

        db::Row row = makeRow(101, 45000.50, true, "Rahul");

        db::RID rid = storage.insertRecord(row);

        assertTrue(rid.pageId != db::INVALID_PAGE_ID,
                   "Inserted record should have a valid page ID");

        assertTrue(rid.slotId == 0,
                   "First record should occupy slot zero");
    }

    filesystem::remove(path);
    cout << "[PASS] Insert Record\n";
}

// Test 3: Read a record
void testReadRecord() {
    auto path = getTestPath("test3");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string());

        db::Row original = makeRow(102, 55000.75, true, "Priya");

        db::RID rid = storage.insertRecord(original);

        db::Row loaded;

        assertTrue(storage.readRecord(rid, loaded),
                   "Inserted record should be readable");

        assertTrue(rowsEqual(original, loaded),
                   "Read record should match inserted record");
    }

    filesystem::remove(path);
    cout << "[PASS] Read Record\n";
}

// Test 4: Serialization of all supported data types
void testDataTypes() {
    auto path = getTestPath("test4");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string());

        db::Row original{{
            int64_t{-12345},
            double{98.765},
            true,
            string{"MiniDB Storage Test"}
        }};

        db::RID rid = storage.insertRecord(original);

        db::Row loaded;

        assertTrue(storage.readRecord(rid, loaded),
                   "Mixed-type record should be readable");

        assertTrue(loaded.values.size() == 4,
                   "Record should contain four values");

        assertTrue(get<int64_t>(loaded.values[0]) == -12345,
                   "Integer value should be preserved");

        assertTrue(get<double>(loaded.values[1]) == 98.765,
                   "Double value should be preserved");

        assertTrue(get<bool>(loaded.values[2]) == true,
                   "Boolean value should be preserved");

        assertTrue(get<string>(loaded.values[3]) == "MiniDB Storage Test",
                   "String value should be preserved");
    }

    filesystem::remove(path);
    cout << "[PASS] Serialization of All Data Types\n";
}

// Test 5: Update a record
void testUpdateRecord() {
    auto path = getTestPath("test5");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string());

        db::Row original = makeRow(103, 35000.0, false, "Amit");

        db::RID rid = storage.insertRecord(original);

        db::Row updated = makeRow(103, 35000.0, true, "Raj");

        assertTrue(storage.updateRecord(rid, updated),
                   "Record update should succeed");

        db::Row loaded;

        assertTrue(storage.readRecord(rid, loaded),
                   "Updated record should be readable");

        assertTrue(rowsEqual(updated, loaded),
                   "Updated values should match");
    }

    filesystem::remove(path);
    cout << "[PASS] Update Record\n";
}

// Test 6: Update with a larger record
void testUpdateLargerRecord() {
    auto path = getTestPath("test6");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string());

        db::Row original = makeRow(104, 1000.0, true, "A");

        db::RID rid = storage.insertRecord(original);

        db::Row larger = makeRow(
            104,
            1000.0,
            true,
            "A much longer name that exceeds the original allocation"
        );

        assertTrue(!storage.updateRecord(rid, larger),
                   "Larger update should fail when it exceeds allocated space");

        db::Row loaded;

        assertTrue(storage.readRecord(rid, loaded),
                   "Original record should remain readable");

        assertTrue(rowsEqual(original, loaded),
                   "Failed update should preserve original record");
    }

    filesystem::remove(path);
    cout << "[PASS] Larger Record Update Rejection\n";
}

// Test 7: Delete a record
void testDeleteRecord() {
    auto path = getTestPath("test7");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string());

        db::Row row = makeRow(105, 25000.0, true, "Kiran");

        db::RID rid = storage.insertRecord(row);

        assertTrue(storage.deleteRecord(rid),
                   "Record deletion should succeed");

        db::Row loaded;

        assertTrue(!storage.readRecord(rid, loaded),
                   "Deleted record should not be readable");

        assertTrue(!storage.deleteRecord(rid),
                   "Deleting the same record twice should fail");
    }

    filesystem::remove(path);
    cout << "[PASS] Delete Record\n";
}

// Test 8: Scan records
void testScanRecords() {
    auto path = getTestPath("test8");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string());

        storage.insertRecord(makeRow(1, 10000.0, true, "A"));
        storage.insertRecord(makeRow(2, 20000.0, false, "B"));
        storage.insertRecord(makeRow(3, 30000.0, true, "C"));

        vector<pair<db::RID, db::Row>> records =
            storage.scanRecords();

        assertTrue(records.size() == 3,
                   "Scan should return three records");

        assertTrue(get<int64_t>(records[0].second.values[0]) == 1,
                   "First scanned record should be correct");

        assertTrue(get<int64_t>(records[1].second.values[0]) == 2,
                   "Second scanned record should be correct");

        assertTrue(get<int64_t>(records[2].second.values[0]) == 3,
                   "Third scanned record should be correct");
    }

    filesystem::remove(path);
    cout << "[PASS] Scan Records\n";
}

// Test 9: Invalid Record IDs
void testInvalidRecordIds() {
    auto path = getTestPath("test9");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string());

        db::RID invalidRid{
            db::INVALID_PAGE_ID,
            0
        };

        db::Row loaded;

        assertTrue(!storage.readRecord(invalidRid, loaded),
                   "Invalid RID should not be readable");

        assertTrue(!storage.updateRecord(
                       invalidRid,
                       makeRow(1, 100.0, true, "Test")),
                   "Invalid RID should not be updated");

        assertTrue(!storage.deleteRecord(invalidRid),
                   "Invalid RID should not be deleted");

        db::RID invalidSlot{0, 100};

        assertTrue(!storage.readRecord(invalidSlot, loaded),
                   "Non-existent slot should not be readable");
    }

    filesystem::remove(path);
    cout << "[PASS] Invalid Record IDs\n";
}

// Test 10: Multiple heap page allocation
void testMultipleHeapPages() {
    auto path = getTestPath("test10");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string(), 2);

        const string payload(500, 'X');

        for (int i = 0; i < 20; ++i) {
            db::Row row{{
                static_cast<int64_t>(i),
                payload
            }};

            storage.insertRecord(row);
        }

        assertTrue(storage.getDiskManager().getPageCount() > 1,
                   "Multiple records should allocate multiple heap pages");

        vector<pair<db::RID, db::Row>> records =
            storage.scanRecords();

        assertTrue(records.size() == 20,
                   "All twenty records should be present");

        for (int i = 0; i < 20; ++i) {
            assertTrue(
                get<int64_t>(records[i].second.values[0]) == i,
                "Record data should remain correct across pages"
            );
        }
    }

    filesystem::remove(path);
    cout << "[PASS] Multiple Heap Page Allocation\n";
}

// Test 11: Persistence after reopening
void testPersistence() {
    auto path = getTestPath("test11");
    filesystem::remove(path);

    db::RID firstRid;
    db::RID secondRid;

    {
        db::StorageManager storage(path.string());

        firstRid = storage.insertRecord(
            makeRow(201, 60000.0, true, "Rahul")
        );

        secondRid = storage.insertRecord(
            makeRow(202, 70000.0, false, "Priya")
        );

        storage.flush();
    }

    {
        db::StorageManager storage(path.string());

        db::Row first;
        db::Row second;

        assertTrue(storage.readRecord(firstRid, first),
                   "First record should persist after reopening");

        assertTrue(storage.readRecord(secondRid, second),
                   "Second record should persist after reopening");

        assertTrue(
            rowsEqual(first, makeRow(201, 60000.0, true, "Rahul")),
            "First record values should persist"
        );

        assertTrue(
            rowsEqual(second, makeRow(202, 70000.0, false, "Priya")),
            "Second record values should persist"
        );

        assertTrue(storage.scanRecords().size() == 2,
                   "Reopened storage should discover both records");
    }

    filesystem::remove(path);
    cout << "[PASS] Persistence After Reopening\n";
}

// Test 12: Flush and buffer pool integration
void testFlushIntegration() {
    auto path = getTestPath("test12");
    filesystem::remove(path);

    {
        db::StorageManager storage(path.string());

        db::RID rid = storage.insertRecord(
            makeRow(301, 80000.0, true, "Database Test")
        );

        storage.flush();

        db::Page diskPage;

        assertTrue(
            storage.getDiskManager().readPage(rid.pageId, diskPage),
            "Heap page should be present on disk after flush"
        );

        assertTrue(
            storage.getBufferPoolManager().getPinnedPageCount() == 0,
            "No pages should remain pinned after operations"
        );
    }

    filesystem::remove(path);
    cout << "[PASS] Flush and Buffer Pool Integration\n";
}

} // namespace

int main() {
    try {
        cout << "\nRunning Storage Manager Tests...\n\n";

        testInitialization();
        testInsertRecord();
        testReadRecord();
        testDataTypes();
        testUpdateRecord();
        testUpdateLargerRecord();
        testDeleteRecord();
        testScanRecords();
        testInvalidRecordIds();
        testMultipleHeapPages();
        testPersistence();
        testFlushIntegration();

        cout << "\nAll Storage Manager tests passed!\n";
    }
    catch (const exception& e) {
        cerr << "\n" << e.what() << '\n';
        return 1;
    }

    return 0;
}
