
#include "db/buffer_pool.hpp"

#include <stdexcept>
#include <utility>

using namespace std;

namespace db {

// ============================================================
// PageGuard Implementation
// ============================================================

PageGuard::PageGuard(
    BufferPoolManager* manager,
    Page* page,
    atomic<bool>* dirtyFlag,
    mutex* pageLatch,
    PageId pageId
)
    : manager_(manager),
      page_(page),
      dirtyFlag_(dirtyFlag),
      pageLatch_(pageLatch),
      pageId_(pageId),
      pageLock_(*pageLatch) {
}


PageGuard::~PageGuard() {

    release();
}


// ============================================================
// Move Constructor
// ============================================================

PageGuard::PageGuard(PageGuard&& other) noexcept
    : manager_(other.manager_),
      page_(other.page_),
      dirtyFlag_(other.dirtyFlag_),
      pageLatch_(other.pageLatch_),
      pageId_(other.pageId_),
      pageLock_(move(other.pageLock_)) {

    other.manager_ = nullptr;
    other.page_ = nullptr;
    other.dirtyFlag_ = nullptr;
    other.pageLatch_ = nullptr;
    other.pageId_ = INVALID_PAGE_ID;
}


// ============================================================
// Move Assignment
// ============================================================

PageGuard& PageGuard::operator=(PageGuard&& other) noexcept {

    if (this != &other) {

        release();

        manager_ = other.manager_;
        page_ = other.page_;
        dirtyFlag_ = other.dirtyFlag_;
        pageLatch_ = other.pageLatch_;
        pageId_ = other.pageId_;

        pageLock_ = move(other.pageLock_);

        other.manager_ = nullptr;
        other.page_ = nullptr;
        other.dirtyFlag_ = nullptr;
        other.pageLatch_ = nullptr;
        other.pageId_ = INVALID_PAGE_ID;
    }

    return *this;
}


// ============================================================
// Page Access
// ============================================================

Page* PageGuard::getPage() {

    return page_;
}


const Page* PageGuard::getPage() const {

    return page_;
}


Page& PageGuard::operator*() {

    if (page_ == nullptr) {

        throw logic_error(
            "Attempted to access an empty PageGuard"
        );
    }

    return *page_;
}


Page* PageGuard::operator->() {

    if (page_ == nullptr) {

        throw logic_error(
            "Attempted to access an empty PageGuard"
        );
    }

    return page_;
}


// ============================================================
// Dirty Page Tracking
// ============================================================

void PageGuard::markDirty() {

    if (dirtyFlag_ != nullptr) {

        dirtyFlag_->store(
            true,
            memory_order_release
        );
    }
}


// ============================================================
// Boolean Conversion
// ============================================================

PageGuard::operator bool() const {

    return page_ != nullptr;
}


// ============================================================
// Drop Guard
// ============================================================

void PageGuard::drop() {

    release();
}


// ============================================================
// Release Page Guard
// ============================================================

void PageGuard::release() {

    if (manager_ == nullptr) {
        return;
    }

    // Capture dirty state before clearing the guard.
    const bool dirty =
        dirtyFlag_ != nullptr &&
        dirtyFlag_->load(memory_order_acquire);

    // Release the page latch before modifying pin metadata.
    if (pageLock_.owns_lock()) {
        pageLock_.unlock();
    }

    manager_->unpinPageInternal(
        pageId_,
        dirty
    );

    manager_ = nullptr;
    page_ = nullptr;
    dirtyFlag_ = nullptr;
    pageLatch_ = nullptr;
    pageId_ = INVALID_PAGE_ID;
}


// ============================================================
// BufferPoolManager Constructor
// ============================================================

BufferPoolManager::BufferPoolManager(
    size_t poolSize,
    DiskManager& diskManager
)
    : poolSize_(poolSize),
      diskManager_(diskManager) {

    if (poolSize_ == 0) {

        throw invalid_argument(
            "Buffer pool size must be greater than zero"
        );
    }

    frames_.reserve(poolSize_);
}


// ============================================================
// Reset Frame Metadata
// ============================================================

void BufferPoolManager::resetFrame(Frame* frame) {

    if (frame == nullptr) {
        return;
    }

    frame->page.reset();

    frame->pinCount = 0;

    frame->isDirty.store(
        false,
        memory_order_release
    );

    frame->isInLRU = false;
}


// ============================================================
// LRU Management
// ============================================================

void BufferPoolManager::addToLRU(Frame* frame) {

    if (frame == nullptr || frame->isInLRU) {
        return;
    }

    const PageId pageId = frame->page.getPageId();

    if (pageId == INVALID_PAGE_ID) {
        return;
    }

    lruList_.push_back(pageId);

    frame->lruPosition = prev(lruList_.end());

    frame->isInLRU = true;
}


void BufferPoolManager::removeFromLRU(Frame* frame) {

    if (frame == nullptr || !frame->isInLRU) {
        return;
    }

    lruList_.erase(frame->lruPosition);

    frame->isInLRU = false;
}


// ============================================================
// Get Available Frame
// ============================================================

BufferPoolManager::Frame*
BufferPoolManager::getAvailableFrame() {

    // poolMutex_ must be held by the caller.

    // Case 1: Allocate a new frame if capacity is available.
    if (frames_.size() < poolSize_) {

        auto frame = make_unique<Frame>();

        Frame* framePointer = frame.get();

        frames_.push_back(move(frame));

        return framePointer;
    }

    // Case 2: No unpinned frame is available.
    if (lruList_.empty()) {
        return nullptr;
    }

    // The front of the LRU list contains the oldest page.
    const PageId victimPageId = lruList_.front();

    auto iterator = pageTable_.find(victimPageId);

    if (iterator == pageTable_.end()) {

        throw logic_error(
            "LRU list and page table are inconsistent"
        );
    }

    Frame* victimFrame = iterator->second;

    if (victimFrame->pinCount != 0) {

        throw logic_error(
            "Attempted to evict a pinned page"
        );
    }

    // Flush dirty pages before eviction.
    if (victimFrame->isDirty.load(memory_order_acquire)) {

        diskManager_.writePage(
            victimPageId,
            victimFrame->page
        );
    }

    // Remove the old page from both structures.
    removeFromLRU(victimFrame);

    pageTable_.erase(iterator);

    resetFrame(victimFrame);

    return victimFrame;
}


// ============================================================
// Fetch Page
// ============================================================

PageGuard BufferPoolManager::fetchPage(PageId pageId) {

    if (pageId == INVALID_PAGE_ID) {
        return PageGuard();
    }

    Frame* frame = nullptr;

    {
        lock_guard<mutex> lock(poolMutex_);

        // Check whether the page already exists in memory.
        auto iterator = pageTable_.find(pageId);

        if (iterator != pageTable_.end()) {

            frame = iterator->second;

            ++frame->pinCount;

            removeFromLRU(frame);
        }
        else {

            // Obtain a free or replaceable frame.
            frame = getAvailableFrame();

            if (frame == nullptr) {
                return PageGuard();
            }

            // Load the requested page from disk.
            if (!diskManager_.readPage(
                    pageId,
                    frame->page
                )) {

                resetFrame(frame);

                return PageGuard();
            }

            frame->pinCount = 1;

            frame->isDirty.store(
                false,
                memory_order_release
            );

            pageTable_[pageId] = frame;
        }
    }

    // Acquire the page latch after releasing poolMutex_.
    return PageGuard(
        this,
        &frame->page,
        &frame->isDirty,
        &frame->pageLatch,
        pageId
    );
}


// ============================================================
// Create New Page
// ============================================================

PageGuard BufferPoolManager::newPage() {

    Frame* frame = nullptr;

    PageId pageId = INVALID_PAGE_ID;

    {
        lock_guard<mutex> lock(poolMutex_);

        frame = getAvailableFrame();

        if (frame == nullptr) {
            return PageGuard();
        }

        // Allocate a page on disk.
        pageId = diskManager_.allocatePage();

        // Initialize the frame.
        resetFrame(frame);

        frame->page.setPageId(pageId);

        frame->pinCount = 1;

        frame->isDirty.store(
            true,
            memory_order_release
        );

        pageTable_[pageId] = frame;
    }

    return PageGuard(
        this,
        &frame->page,
        &frame->isDirty,
        &frame->pageLatch,
        pageId
    );
}


// ============================================================
// Delete Page From Buffer Pool
// ============================================================

bool BufferPoolManager::deletePage(PageId pageId) {

    lock_guard<mutex> lock(poolMutex_);

    auto iterator = pageTable_.find(pageId);

    // Page is not currently cached.
    if (iterator == pageTable_.end()) {
        return true;
    }

    Frame* frame = iterator->second;

    // A pinned page cannot be removed.
    if (frame->pinCount > 0) {
        return false;
    }

    removeFromLRU(frame);

    pageTable_.erase(iterator);

    resetFrame(frame);

    return true;
}


// ============================================================
// Internal Unpin Operation
// ============================================================

void BufferPoolManager::unpinPageInternal(
    PageId pageId,
    bool isDirty
) {

    lock_guard<mutex> lock(poolMutex_);

    auto iterator = pageTable_.find(pageId);

    if (iterator == pageTable_.end()) {
        return;
    }

    Frame* frame = iterator->second;

    if (frame->pinCount == 0) {

        throw logic_error(
            "Page is already unpinned"
        );
    }

    if (isDirty) {

        frame->isDirty.store(
            true,
            memory_order_release
        );
    }

    --frame->pinCount;

    // Add the page to LRU when its pin count reaches zero.
    if (frame->pinCount == 0) {
        addToLRU(frame);
    }
}


// ============================================================
// Public Unpin Operation
// ============================================================

void BufferPoolManager::unpinPage(
    PageId pageId,
    bool isDirty
) {

    unpinPageInternal(
        pageId,
        isDirty
    );
}


// ============================================================
// Flush Single Page
// ============================================================

void BufferPoolManager::flushPage(PageId pageId) {

    lock_guard<mutex> poolLock(poolMutex_);

    auto iterator = pageTable_.find(pageId);

    if (iterator == pageTable_.end()) {
        return;
    }

    Frame* frame = iterator->second;

    // The caller must not hold a PageGuard for this page.
    lock_guard<mutex> pageLock(frame->pageLatch);

    diskManager_.writePage(
        pageId,
        frame->page
    );

    frame->isDirty.store(
        false,
        memory_order_release
    );
}


// ============================================================
// Flush All Dirty Pages
// ============================================================

void BufferPoolManager::flushAllPages() {

    lock_guard<mutex> poolLock(poolMutex_);

    for (auto& framePointer : frames_) {

        Frame* frame = framePointer.get();

        const PageId pageId =
            frame->page.getPageId();

        if (pageId == INVALID_PAGE_ID) {
            continue;
        }

        // Skip clean pages.
        if (!frame->isDirty.load(memory_order_acquire)) {
            continue;
        }

        // The caller must ensure no PageGuard is held
        // for any page being flushed.
        lock_guard<mutex> pageLock(frame->pageLatch);

        diskManager_.writePage(
            pageId,
            frame->page
        );

        frame->isDirty.store(
            false,
            memory_order_release
        );
    }

    diskManager_.flush();
}


// ============================================================
// Buffer Pool Capacity
// ============================================================

size_t BufferPoolManager::getPoolSize() const {

    return poolSize_;
}


// ============================================================
// Count Pinned Frames
// ============================================================

size_t BufferPoolManager::getPinnedPageCount() const {

    lock_guard<mutex> lock(poolMutex_);

    size_t pinnedCount = 0;

    for (const auto& framePointer : frames_) {

        if (framePointer->pinCount > 0) {
            ++pinnedCount;
        }
    }

    return pinnedCount;
}

} // namespace db
