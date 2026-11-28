
#pragma once

#include "db/page.hpp"

#include <filesystem>
#include <mutex>

namespace db {

class DiskManager {
public:
    explicit DiskManager(const std::filesystem::path& filePath);

    DiskManager(const DiskManager&) = delete;

    DiskManager& operator=(const DiskManager&) = delete;

    PageId allocatePage();

    bool readPage(
        PageId pageId,
        Page& destination
    ) const;

    void writePage(
        PageId pageId,
        const Page& source
    );

    void flush();

    PageId getPageCount() const;

private:
    std::filesystem::path filePath_;

    mutable std::mutex diskMutex_;
};

} // namespace db
