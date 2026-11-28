
#include "db/disk_manager.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

namespace {

void assertTrue(bool condition, const string& message) {
    if (!condition) {
        throw runtime_error("Test failed: " + message);
    }
}

filesystem::path getTestPath(const string& name) {
    return filesystem::temp_directory_path() /
           ("minidb_disk_" + name + ".db");
}

// Test 1: Disk Manager initialization
void testInitialization() {
    auto path = getTestPath("test1");
    filesystem::remove(path);

    db::DiskManager disk(path);

    assertTrue(filesystem::exists(path),
               "Database file should be created");

    assertTrue(disk.getPageCount() == 0,
               "Initial page count should be zero");

    filesystem::remove(path);

    cout << "[PASS] Disk Manager Initialization\n";
}

// Test 2: Invalid empty file path
void testInvalidFilePath() {
    bool exceptionThrown = false;

    try {
        db::DiskManager disk("");
    }
    catch (const invalid_argument&) {
        exceptionThrown = true;
    }

    assertTrue(exceptionThrown,
               "Empty database path should throw invalid_argument");

    cout << "[PASS] Invalid File Path\n";
}

// Test 3: Page allocation
void testPageAllocation() {
    auto path = getTestPath("test3");
    filesystem::remove(path);

    db::DiskManager disk(path);

    db::PageId first = disk.allocatePage();
    db::PageId second = disk.allocatePage();
    db::PageId third = disk.allocatePage();

    assertTrue(first == 0, "First page ID should be zero");
    assertTrue(second == 1, "Second page ID should be one");
    assertTrue(third == 2, "Third page ID should be two");

    assertTrue(disk.getPageCount() == 3,
               "Page count should be three");

    filesystem::remove(path);

    cout << "[PASS] Page Allocation\n";
}

// Test 4: Zero-initialized page
void testZeroInitializedPage() {
    auto path = getTestPath("test4");
    filesystem::remove(path);

    db::DiskManager disk(path);

    db::PageId pageId = disk.allocatePage();

    db::Page page;

    assertTrue(disk.readPage(pageId, page),
               "Allocated page should be readable");

    for (size_t i = 0; i < db::PAGE_SIZE; ++i) {
        assertTrue(page.getData()[i] == 0,
                   "Newly allocated page should contain zeros");
    }

    filesystem::remove(path);

    cout << "[PASS] Zero Initialized Page\n";
}

// Test 5: Write and read page
void testWriteAndReadPage() {
    auto path = getTestPath("test5");
    filesystem::remove(path);

    db::DiskManager disk(path);

    db::PageId pageId = disk.allocatePage();

    db::Page page;
    page.setPageId(pageId);

    page.getData()[0] = 42;
    page.getData()[100] = 99;
    page.getData()[db::PAGE_SIZE - 1] = 255;

    disk.writePage(pageId, page);

    db::Page loadedPage;

    assertTrue(disk.readPage(pageId, loadedPage),
               "Page should be readable after writing");

    assertTrue(loadedPage.getPageId() == pageId,
               "Loaded page ID should match");

    assertTrue(loadedPage.getData()[0] == 42,
               "First byte should match");

    assertTrue(loadedPage.getData()[100] == 99,
               "Middle byte should match");

    assertTrue(loadedPage.getData()[db::PAGE_SIZE - 1] == 255,
               "Last byte should match");

    filesystem::remove(path);

    cout << "[PASS] Write and Read Page\n";
}

// Test 6: Read invalid page
void testReadInvalidPage() {
    auto path = getTestPath("test6");
    filesystem::remove(path);

    db::DiskManager disk(path);

    db::Page page;

    assertTrue(!disk.readPage(0, page),
               "Reading unallocated page should return false");

    assertTrue(!disk.readPage(db::INVALID_PAGE_ID, page),
               "Reading invalid page ID should return false");

    filesystem::remove(path);

    cout << "[PASS] Read Invalid Page\n";
}

// Test 7: Write to unallocated page
void testWriteUnallocatedPage() {
    auto path = getTestPath("test7");
    filesystem::remove(path);

    db::DiskManager disk(path);

    db::Page page;

    bool exceptionThrown = false;

    try {
        disk.writePage(0, page);
    }
    catch (const out_of_range&) {
        exceptionThrown = true;
    }

    assertTrue(exceptionThrown,
               "Writing to unallocated page should throw out_of_range");

    filesystem::remove(path);

    cout << "[PASS] Write Unallocated Page\n";
}

// Test 8: Persistence after reopening
void testPersistence() {
    auto path = getTestPath("test8");
    filesystem::remove(path);

    db::PageId pageId;

    {
        db::DiskManager disk(path);

        pageId = disk.allocatePage();

        db::Page page;
        page.setPageId(pageId);

        page.getData()[0] = 77;
        page.getData()[500] = 123;

        disk.writePage(pageId, page);
        disk.flush();
    }

    {
        db::DiskManager disk(path);

        assertTrue(disk.getPageCount() == 1,
                   "Page count should persist after reopening");

        db::Page loadedPage;

        assertTrue(disk.readPage(pageId, loadedPage),
                   "Previously stored page should be readable");

        assertTrue(loadedPage.getData()[0] == 77,
                   "First byte should persist");

        assertTrue(loadedPage.getData()[500] == 123,
                   "Other page data should persist");
    }

    filesystem::remove(path);

    cout << "[PASS] Persistence After Reopening\n";
}

// Test 9: Multiple pages maintain independent data
void testMultiplePages() {
    auto path = getTestPath("test9");
    filesystem::remove(path);

    db::DiskManager disk(path);

    db::PageId firstId = disk.allocatePage();
    db::PageId secondId = disk.allocatePage();
    db::PageId thirdId = disk.allocatePage();

    db::Page first;
    db::Page second;
    db::Page third;

    first.getData()[0] = 10;
    second.getData()[0] = 20;
    third.getData()[0] = 30;

    disk.writePage(firstId, first);
    disk.writePage(secondId, second);
    disk.writePage(thirdId, third);

    db::Page loadedFirst;
    db::Page loadedSecond;
    db::Page loadedThird;

    assertTrue(disk.readPage(firstId, loadedFirst),
               "First page should be readable");

    assertTrue(disk.readPage(secondId, loadedSecond),
               "Second page should be readable");

    assertTrue(disk.readPage(thirdId, loadedThird),
               "Third page should be readable");

    assertTrue(loadedFirst.getData()[0] == 10,
               "First page data should remain independent");

    assertTrue(loadedSecond.getData()[0] == 20,
               "Second page data should remain independent");

    assertTrue(loadedThird.getData()[0] == 30,
               "Third page data should remain independent");

    filesystem::remove(path);

    cout << "[PASS] Multiple Independent Pages\n";
}

// Test 10: Invalid file alignment
void testInvalidFileAlignment() {
    auto path = getTestPath("test10");
    filesystem::remove(path);

    {
        db::DiskManager disk(path);
        disk.allocatePage();
    }

    // Append one extra byte to corrupt page alignment.
    {
        ofstream file(path, ios::binary | ios::app);
        file.put('X');
    }

    bool exceptionThrown = false;

    try {
        db::DiskManager disk(path);
        disk.getPageCount();
    }
    catch (const runtime_error&) {
        exceptionThrown = true;
    }

    assertTrue(exceptionThrown,
               "Misaligned database file should throw runtime_error");

    filesystem::remove(path);

    cout << "[PASS] Invalid File Alignment\n";
}

} // namespace

int main() {
    try {
        cout << "\nRunning Disk Manager Tests...\n\n";

        testInitialization();
        testInvalidFilePath();
        testPageAllocation();
        testZeroInitializedPage();
        testWriteAndReadPage();
        testReadInvalidPage();
        testWriteUnallocatedPage();
        testPersistence();
        testMultiplePages();
        testInvalidFileAlignment();

        cout << "\nAll Disk Manager tests passed!\n";
    }
    catch (const exception& e) {
        cerr << "\n" << e.what() << '\n';
        return 1;
    }

    return 0;
}
