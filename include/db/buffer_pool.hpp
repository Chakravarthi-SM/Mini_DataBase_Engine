
#pragma once

#include "db/disk_manager.hpp"
#include "db/page.hpp"

#include <atomic>
#include <cstddef>
#include <list>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace db {

class BufferPoolManager;

class PageGuard {
public:
    PageGuard() = default;

    PageGuard(
        BufferPoolManager* manager,
        Page* page,
        std::atomic<bool>* dirtyFlag,
        std::mutex* pageLatch,
        PageId pageId
    );

    ~PageGuard();

    PageGuard(const PageGuard&) = delete;

    PageGuard& operator=(const PageGuard&) = delete;

    PageGuard(PageGuard&& other) noexcept;

    PageGuard& operator=(PageGuard&& other) noexcept;

    Page* getPage();

    const Page* getPage() const;

    Page& operator*();

    Page* operator->();

    void markDirty();

    explicit operator bool() const;

    void drop();

private:
    void release();

    BufferPoolManager* manager_ = nullptr;

    Page* page_ = nullptr;

    std::atomic<bool>* dirtyFlag_ = nullptr;

    std::mutex* pageLatch_ = nullptr;

    PageId pageId_ = INVALID_PAGE_ID;

    std::unique_lock<std::mutex> pageLock_;
};


class BufferPoolManager {
public:
    BufferPoolManager(
        std::size_t poolSize,
        DiskManager& diskManager
    );

    BufferPoolManager(const BufferPoolManager&) = delete;

    BufferPoolManager& operator=(const BufferPoolManager&) = delete;

    PageGuard fetchPage(PageId pageId);

    PageGuard newPage();

    bool deletePage(PageId pageId);

    void unpinPage(PageId pageId, bool isDirty);

    void flushPage(PageId pageId);

    void flushAllPages();

    std::size_t getPoolSize() const;

    std::size_t getPinnedPageCount() const;

private:
    struct Frame {
        Page page;

        std::size_t pinCount = 0;

        std::atomic<bool> isDirty{false};

        std::mutex pageLatch;

        bool isInLRU = false;

        std::list<PageId>::iterator lruPosition;
    };

    Frame* getAvailableFrame();

    void addToLRU(Frame* frame);

    void removeFromLRU(Frame* frame);

    void unpinPageInternal(PageId pageId, bool isDirty);

    void resetFrame(Frame* frame);

    std::size_t poolSize_;

    DiskManager& diskManager_;

    std::vector<std::unique_ptr<Frame>> frames_;

    std::unordered_map<PageId, Frame*> pageTable_;

    std::list<PageId> lruList_;

    mutable std::mutex poolMutex_;

    friend class PageGuard;
};

} // namespace db
