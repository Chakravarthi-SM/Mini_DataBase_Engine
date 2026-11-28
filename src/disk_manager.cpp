
#include "db/disk_manager.hpp"

#include <fstream>
#include <limits>
#include <stdexcept>
#include <system_error>

using namespace std;

namespace db {

namespace {

// ============================================================
// Get Database File Size
// ============================================================

uintmax_t getDatabaseFileSize(
    const filesystem::path& filePath
) {

    error_code error;

    const uintmax_t fileSize =
        filesystem::file_size(filePath, error);

    if (error) {

        throw system_error(
            error,
            "Unable to determine database file size"
        );
    }

    return fileSize;
}


// ============================================================
// Validate File Alignment
// ============================================================

PageId getTotalPages(uintmax_t fileSize) {

    if (fileSize % PAGE_SIZE != 0) {

        throw runtime_error(
            "Database file is not page-aligned"
        );
    }

    const uintmax_t totalPages =
        fileSize / PAGE_SIZE;

    if (totalPages >
        static_cast<uintmax_t>(
            numeric_limits<PageId>::max()
        )) {

        throw overflow_error(
            "Database contains too many pages"
        );
    }

    return static_cast<PageId>(totalPages);
}


// ============================================================
// Calculate Page Offset
// ============================================================

streamoff getPageOffset(PageId pageId) {

    const uintmax_t maxOffset =
        static_cast<uintmax_t>(
            numeric_limits<streamoff>::max()
        );

    const uintmax_t maxPageId =
        maxOffset / PAGE_SIZE;

    if (static_cast<uintmax_t>(pageId) > maxPageId) {

        throw overflow_error(
            "Page ID exceeds maximum file offset"
        );
    }

    return static_cast<streamoff>(
        static_cast<uintmax_t>(pageId) * PAGE_SIZE
    );
}

} // namespace


// ============================================================
// Constructor
// ============================================================

DiskManager::DiskManager(
    const filesystem::path& filePath
)
    : filePath_(filePath) {

    if (filePath_.empty()) {

        throw invalid_argument(
            "Database file path cannot be empty"
        );
    }

    // Create parent directories when required.
    if (filePath_.has_parent_path()) {

        filesystem::create_directories(
            filePath_.parent_path()
        );
    }

    // Create the database file if it does not exist.
    ofstream file(
        filePath_,
        ios::binary | ios::app
    );

    if (!file.is_open()) {

        throw runtime_error(
            "Unable to create database file"
        );
    }
}


// ============================================================
// Get Number of Allocated Pages
// ============================================================

PageId DiskManager::getPageCount() const {

    lock_guard<mutex> lock(diskMutex_);

    const uintmax_t fileSize =
        getDatabaseFileSize(filePath_);

    return getTotalPages(fileSize);
}


// ============================================================
// Allocate New Page
// ============================================================

PageId DiskManager::allocatePage() {

    lock_guard<mutex> lock(diskMutex_);

    const uintmax_t fileSize =
        getDatabaseFileSize(filePath_);

    const PageId totalPages =
        getTotalPages(fileSize);

    const PageId newPageId = totalPages;

    const streamoff offset =
        getPageOffset(newPageId);

    // Initialize a zero-filled page.
    Page newPage;

    newPage.setPageId(newPageId);

    fstream file(
        filePath_,
        ios::binary | ios::in | ios::out
    );

    if (!file.is_open()) {

        throw runtime_error(
            "Unable to open database file for page allocation"
        );
    }

    file.seekp(offset);

    if (!file.good()) {

        throw runtime_error(
            "Failed to seek to new page position"
        );
    }

    file.write(
        reinterpret_cast<const char*>(
            newPage.getData()
        ),
        static_cast<streamsize>(PAGE_SIZE)
    );

    file.flush();

    if (!file.good()) {

        throw runtime_error(
            "Failed to allocate database page"
        );
    }

    return newPageId;
}


// ============================================================
// Read Existing Page
// ============================================================

bool DiskManager::readPage(
    PageId pageId,
    Page& destination
) const {

    lock_guard<mutex> lock(diskMutex_);

    const uintmax_t fileSize =
        getDatabaseFileSize(filePath_);

    const PageId totalPages =
        getTotalPages(fileSize);

    // Requested page does not exist.
    if (pageId >= totalPages) {
        return false;
    }

    const streamoff offset =
        getPageOffset(pageId);

    ifstream file(
        filePath_,
        ios::binary
    );

    if (!file.is_open()) {

        throw runtime_error(
            "Unable to open database file for reading"
        );
    }

    file.seekg(offset);

    if (!file.good()) {

        throw runtime_error(
            "Failed to seek to requested page"
        );
    }

    file.read(
        reinterpret_cast<char*>(
            destination.getData()
        ),
        static_cast<streamsize>(PAGE_SIZE)
    );

    if (file.gcount() !=
        static_cast<streamsize>(PAGE_SIZE)) {

        throw runtime_error(
            "Failed to read complete database page"
        );
    }

    destination.setPageId(pageId);

    return true;
}


// ============================================================
// Write Existing Page
// ============================================================

void DiskManager::writePage(
    PageId pageId,
    const Page& source
) {

    lock_guard<mutex> lock(diskMutex_);

    const uintmax_t fileSize =
        getDatabaseFileSize(filePath_);

    const PageId totalPages =
        getTotalPages(fileSize);

    if (pageId >= totalPages) {

        throw out_of_range(
            "Cannot write to an unallocated page"
        );
    }

    const streamoff offset =
        getPageOffset(pageId);

    fstream file(
        filePath_,
        ios::binary | ios::in | ios::out
    );

    if (!file.is_open()) {

        throw runtime_error(
            "Unable to open database file for writing"
        );
    }

    file.seekp(offset);

    if (!file.good()) {

        throw runtime_error(
            "Failed to seek to page position for writing"
        );
    }

    file.write(
        reinterpret_cast<const char*>(
            source.getData()
        ),
        static_cast<streamsize>(PAGE_SIZE)
    );

    file.flush();

    if (!file.good()) {

        throw runtime_error(
            "Failed to write database page"
        );
    }
}


// ============================================================
// Flush Database File
// ============================================================

void DiskManager::flush() {

    lock_guard<mutex> lock(diskMutex_);

    fstream file(
        filePath_,
        ios::binary | ios::in | ios::out
    );

    if (!file.is_open()) {

        throw runtime_error(
            "Unable to open database file for flushing"
        );
    }

    file.flush();

    if (!file.good()) {

        throw runtime_error(
            "Failed to flush database file"
        );
    }
}

} // namespace db
