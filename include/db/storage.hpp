
#pragma once

#include "db/buffer_pool.hpp"
#include "db/table.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace db {

class StorageManager {
public:
    explicit StorageManager(
        const std::string& filePath,
        std::size_t bufferPoolSize = 64
    );

    StorageManager(const StorageManager&) = delete;

    StorageManager& operator=(const StorageManager&) = delete;

    ~StorageManager();

    RID insertRecord(const Row& row);

    bool readRecord(
        const RID& rid,
        Row& row
    );

    bool updateRecord(
        const RID& rid,
        const Row& row
    );

    bool deleteRecord(const RID& rid);

    std::vector<std::pair<RID, Row>> scanRecords();

    void flush();

    DiskManager& getDiskManager();

    BufferPoolManager& getBufferPoolManager();

private:
    static constexpr std::uint32_t PAGE_MAGIC = 0x4D444250;

    static constexpr std::size_t HEADER_SIZE = 12;

    static constexpr std::size_t SLOT_SIZE = 4;

    struct Slot {
        std::uint16_t offset;
        std::uint16_t length;
    };

    bool initializePage(Page& page);

    bool insertIntoPage(
        Page& page,
        const std::vector<std::uint8_t>& record,
        std::uint16_t& slotId
    );

    bool readFromPage(
        const Page& page,
        std::uint16_t slotId,
        std::vector<std::uint8_t>& record
    ) const;

    bool updateInPage(
        Page& page,
        std::uint16_t slotId,
        const std::vector<std::uint8_t>& record
    );

    bool deleteFromPage(
        Page& page,
        std::uint16_t slotId
    );

    std::vector<std::uint8_t> serializeRow(
        const Row& row
    ) const;

    Row deserializeRow(
        const std::vector<std::uint8_t>& data
    ) const;

    PageId allocateHeapPage();

    DiskManager diskManager_;

    BufferPoolManager bufferPoolManager_;

    std::vector<PageId> heapPages_;
};

} // namespace db
