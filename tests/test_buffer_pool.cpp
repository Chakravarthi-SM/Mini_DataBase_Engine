
#include "db/buffer_pool.hpp"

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

// Test 1: Buffer pool initialization
void testPoolInitialization() {
    const auto path = filesystem::temp_directory_path() / "minidb_bp_test1.db";
    filesystem::remove(path);

    db::DiskManager disk(path);
    db::BufferPoolManager pool(3, disk);

    assertTrue(pool.getPoolSize() == 3, "Pool capacity should be 3");
    assertTrue(pool.getPinnedPageCount() == 0, "Initially no pages should be pinned");

    filesystem::remove(path);
    cout << "[PASS] Pool Initialization\n";
}

// Test 2: Invalid pool size
void testInvalidPoolSize() {
    const auto path = filesystem::temp_directory_path() / "minidb_bp_test2.db";
    filesystem::remove(path);

    db::DiskManager disk(path);

    bool exceptionThrown = false;

    try {
        db::BufferPoolManager pool(0, disk);
    }
    catch (const invalid_argument&) {
        exceptionThrown = true;
    }

    assertTrue(exceptionThrown, "Zero-sized pool should throw invalid_argument");

    filesystem::remove(path);
    cout << "[PASS] Invalid Pool Size\n";
}

// Test 3: Create a new page
void testNewPage() {
    const auto path = filesystem::temp_directory_path() / "minidb_bp_test3.db";
    filesystem::remove(path);

    db::DiskManager disk(path);
    db::BufferPoolManager pool(3, disk);

    db::PageId pageId = db::INVALID_PAGE_ID;

    {
        auto guard = pool.newPage();

        assertTrue(static_cast<bool>(guard), "New page should be created");
        assertTrue(guard->getPageId() != db::INVALID_PAGE_ID,
                   "New page should have a valid ID");

        pageId = guard->getPageId();

        assertTrue(pool.getPinnedPageCount() == 1,
                   "New page should be pinned");

        guard->getData()[0] = 42;
        guard.markDirty();
    }

    assertTrue(pool.getPinnedPageCount() == 0,
               "PageGuard destruction should unpin the page");

    pool.flushAllPages();

    db::Page loadedPage;
    assertTrue(disk.readPage(pageId, loadedPage),
               "Created page should exist on disk");

    assertTrue(loadedPage.getData()[0] == 42,
               "Written page data should persist");

    filesystem::remove(path);
    cout << "[PASS] New Page Creation\n";
}

// Test 4: Fetch an existing page
void testFetchPage() {
    const auto path = filesystem::temp_directory_path() / "minidb_bp_test4.db";
    filesystem::remove(path);

    db::DiskManager disk(path);
    db::BufferPoolManager pool(3, disk);

    db::PageId pageId;

    {
        auto guard = pool.newPage();
        assertTrue(static_cast<bool>(guard), "Page creation should succeed");

        pageId = guard->getPageId();
        guard->getData()[0] = 99;
        guard.markDirty();
    }

    {
        auto guard = pool.fetchPage(pageId);

        assertTrue(static_cast<bool>(guard), "Existing page should be fetched");
        assertTrue(guard->getPageId() == pageId, "Fetched page ID should match");
        assertTrue(guard->getData()[0] == 99, "Fetched page data should match");
    }

    assertTrue(pool.getPinnedPageCount() == 0,
               "Fetched page should be unpinned after guard destruction");

    filesystem::remove(path);
    cout << "[PASS] Fetch Existing Page\n";
}

// Test 5: Invalid page fetch
void testInvalidFetch() {
    const auto path = filesystem::temp_directory_path() / "minidb_bp_test5.db";
    filesystem::remove(path);

    db::DiskManager disk(path);
    db::BufferPoolManager pool(2, disk);

    auto guard = pool.fetchPage(db::INVALID_PAGE_ID);

    assertTrue(!static_cast<bool>(guard),
               "Invalid page ID should return an empty guard");

    cout << "[PASS] Invalid Page Fetch\n";
}

// Test 6: Buffer pool capacity
void testPoolCapacity() {
    const auto path = filesystem::temp_directory_path() / "minidb_bp_test6.db";
    filesystem::remove(path);

    db::DiskManager disk(path);
    db::BufferPoolManager pool(2, disk);

    {
        auto first = pool.newPage();
        auto second = pool.newPage();

        assertTrue(static_cast<bool>(first), "First page should be created");
        assertTrue(static_cast<bool>(second), "Second page should be created");

        auto third = pool.newPage();

        assertTrue(!static_cast<bool>(third),
                   "Pool should reject allocation when all frames are pinned");
    }

    assertTrue(pool.getPinnedPageCount() == 0,
               "All pages should be unpinned after guards are destroyed");

    filesystem::remove(path);
    cout << "[PASS] Buffer Pool Capacity\n";
}


// Test 7: LRU page replacement
void testLRUReplacement() {
    const auto path =
        filesystem::temp_directory_path() / "minidb_bp_test7.db";

    filesystem::remove(path);

    db::DiskManager disk(path);
    db::BufferPoolManager pool(2, disk);

    db::PageId firstId;
    db::PageId secondId;
    db::PageId thirdId;

    // Create first page
    {
        auto first = pool.newPage();
        assertTrue(static_cast<bool>(first), "First page creation");
        firstId = first->getPageId();
    }

    // Create second page
    {
        auto second = pool.newPage();
        assertTrue(static_cast<bool>(second), "Second page creation");
        secondId = second->getPageId();
    }

    // Access first page, making second page least recently used
    {
        auto first = pool.fetchPage(firstId);
        assertTrue(static_cast<bool>(first), "First page should be fetched");
    }

    // Create third page, which should evict second page
    {
        auto third = pool.newPage();
        assertTrue(static_cast<bool>(third), "Third page should be created");
        thirdId = third->getPageId();
    }

    // Pin both remaining pages
    auto first = pool.fetchPage(firstId);
    auto third = pool.fetchPage(thirdId);

    assertTrue(static_cast<bool>(first),
               "First page should remain cached");

    assertTrue(static_cast<bool>(third),
               "Third page should remain cached");

    // Both frames are pinned, so the evicted second page
    // cannot be loaded into the buffer pool.
    auto second = pool.fetchPage(secondId);

    assertTrue(!static_cast<bool>(second),
               "Evicted page should not load when all frames are pinned");

    first.drop();
    third.drop();

    // Confirm the evicted page was written to disk
    db::Page diskPage;

    assertTrue(disk.readPage(secondId, diskPage),
               "Evicted page should remain available on disk");

    filesystem::remove(path);

    cout << "[PASS] LRU Replacement\n";
}


// Test 8: Delete a pinned page
void testDeletePinnedPage() {
    const auto path = filesystem::temp_directory_path() / "minidb_bp_test8.db";
    filesystem::remove(path);

    db::DiskManager disk(path);
    db::BufferPoolManager pool(2, disk);

    auto guard = pool.newPage();
    const db::PageId pageId = guard->getPageId();

    assertTrue(!pool.deletePage(pageId),
               "Pinned page should not be deleted");

    guard.drop();

    assertTrue(pool.deletePage(pageId),
               "Unpinned page should be deleted");

    cout << "[PASS] Delete Pinned and Unpinned Page\n";
}

// Test 9: Flush a dirty page
void testFlushPage() {
    const auto path = filesystem::temp_directory_path() / "minidb_bp_test9.db";
    filesystem::remove(path);

    db::DiskManager disk(path);
    db::BufferPoolManager pool(2, disk);

    db::PageId pageId;

    {
        auto guard = pool.newPage();

        pageId = guard->getPageId();
        guard->getData()[0] = 123;
        guard.markDirty();
    }

    pool.flushPage(pageId);

    db::Page loadedPage;

    assertTrue(disk.readPage(pageId, loadedPage),
               "Flushed page should be readable from disk");

    assertTrue(loadedPage.getData()[0] == 123,
               "Flushed page should preserve its data");

    filesystem::remove(path);
    cout << "[PASS] Dirty Page Flush\n";
}

// Test 10: PageGuard move semantics
void testPageGuardMove() {
    const auto path = filesystem::temp_directory_path() / "minidb_bp_test10.db";
    filesystem::remove(path);

    db::DiskManager disk(path);
    db::BufferPoolManager pool(2, disk);

    {
        auto original = pool.newPage();

        assertTrue(pool.getPinnedPageCount() == 1,
                   "Page should initially be pinned");

        auto moved = std::move(original);

        assertTrue(static_cast<bool>(moved),
                   "Moved guard should remain valid");

        assertTrue(!static_cast<bool>(original),
                   "Original guard should become empty");

        assertTrue(pool.getPinnedPageCount() == 1,
                   "Moving guard should not change pin count");
    }

    assertTrue(pool.getPinnedPageCount() == 0,
               "Moved guard destruction should unpin page");

    filesystem::remove(path);
    cout << "[PASS] PageGuard Move Semantics\n";
}

} // namespace

int main() {
    try {
        cout << "\nRunning Buffer Pool Tests...\n\n";

        testPoolInitialization();
        testInvalidPoolSize();
        testNewPage();
        testFetchPage();
        testInvalidFetch();
        testPoolCapacity();
        testLRUReplacement();
        testDeletePinnedPage();
        testFlushPage();
        testPageGuardMove();

        cout << "\nAll Buffer Pool tests passed!\n";
    }
    catch (const exception& e) {
        cerr << "\n" << e.what() << '\n';
        return 1;
    }

    return 0;
}
