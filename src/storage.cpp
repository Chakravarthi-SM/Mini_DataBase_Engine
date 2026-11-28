
#include "db/storage.hpp"

#include <cstring>
#include <limits>
#include <stdexcept>

using namespace std;

namespace db {
namespace {

// ============================================================
// Primitive Serialization Helpers
// ============================================================

template <typename T>
void writeValue(
    uint8_t* destination,
    size_t offset,
    const T& value
) {
    memcpy(destination + offset, &value, sizeof(T));
}

template <typename T>
T readValue(
    const uint8_t* source,
    size_t offset
) {
    T value{};

    memcpy(&value, source + offset, sizeof(T));

    return value;
}


// ============================================================
// Page Header Validation
// ============================================================

bool validPageHeader(
    const uint8_t* data,
    uint32_t magic,
    size_t headerSize,
    size_t slotSize,
    size_t pageSize
) {

    if (readValue<uint32_t>(data, 0) != magic) {
        return false;
    }

    const uint16_t slotCount =
        readValue<uint16_t>(data, 4);

    const uint16_t freeStart =
        readValue<uint16_t>(data, 6);

    const uint16_t freeEnd =
        readValue<uint16_t>(data, 8);

    const size_t expectedFreeStart =
        headerSize +
        static_cast<size_t>(slotCount) * slotSize;

    return freeStart == expectedFreeStart &&
           freeStart <= freeEnd &&
           freeEnd <= pageSize;
}


// ============================================================
// Record Slot Validation
// ============================================================

bool validRecordBounds(
    const uint8_t* data,
    size_t slotOffset,
    size_t freeEnd,
    size_t pageSize,
    uint16_t& recordOffset,
    uint16_t& recordLength
) {

    recordOffset = readValue<uint16_t>(
        data,
        slotOffset
    );

    recordLength = readValue<uint16_t>(
        data,
        slotOffset + sizeof(uint16_t)
    );

    // A zero-length slot represents a deleted record.
    if (recordLength == 0) {
        return false;
    }

    // Record data is allocated from the end of the page.
    if (recordOffset < freeEnd ||
        recordOffset > pageSize ||
        recordLength > pageSize - recordOffset) {

        return false;
    }

    return true;
}

} // namespace


// ============================================================
// Constructor and Destructor
// ============================================================

StorageManager::StorageManager(
    const string& filePath,
    size_t bufferPoolSize
)
    : diskManager_(filePath),
      bufferPoolManager_(bufferPoolSize, diskManager_) {

    // Discover existing heap pages when reopening the database.
    const PageId totalPages = diskManager_.getPageCount();

    for (PageId pageId = 0; pageId < totalPages; ++pageId) {

        auto guard = bufferPoolManager_.fetchPage(pageId);

        if (!guard) {
            continue;
        }

        const uint32_t magic = readValue<uint32_t>(
            guard->getData(),
            0
        );

        if (magic == PAGE_MAGIC) {
            heapPages_.push_back(pageId);
        }
    }
}


StorageManager::~StorageManager() {

    try {
        flush();
    }
    catch (...) {
        // Destructors must not propagate exceptions.
    }
}


// ============================================================
// Initialize Heap Page
// ============================================================

bool StorageManager::initializePage(Page& page) {

    // Preserve the existing page ID.
    memset(page.getData(), 0, PAGE_SIZE);

    uint8_t* data = page.getData();

    const uint32_t magic = PAGE_MAGIC;

    const uint16_t slotCount = 0;

    const uint16_t freeStart =
        static_cast<uint16_t>(HEADER_SIZE);

    const uint16_t freeEnd =
        static_cast<uint16_t>(PAGE_SIZE);

    writeValue(data, 0, magic);
    writeValue(data, 4, slotCount);
    writeValue(data, 6, freeStart);
    writeValue(data, 8, freeEnd);

    return true;
}


// ============================================================
// Allocate Heap Page
// ============================================================

PageId StorageManager::allocateHeapPage() {

    const PageId pageId = diskManager_.allocatePage();

    auto guard = bufferPoolManager_.fetchPage(pageId);

    if (!guard) {

        throw runtime_error(
            "Unable to fetch newly allocated page"
        );
    }

    guard->setPageId(pageId);

    initializePage(*guard);

    guard.markDirty();

    heapPages_.push_back(pageId);

    return pageId;
}


// ============================================================
// Insert Record Into Page
// ============================================================

bool StorageManager::insertIntoPage(
    Page& page,
    const vector<uint8_t>& record,
    uint16_t& slotId
) {

    if (record.empty() ||
        record.size() > numeric_limits<uint16_t>::max()) {

        return false;
    }

    uint8_t* data = page.getData();

    if (!validPageHeader(
            data,
            PAGE_MAGIC,
            HEADER_SIZE,
            SLOT_SIZE,
            PAGE_SIZE
        )) {

        return false;
    }

    uint16_t slotCount = readValue<uint16_t>(data, 4);

    uint16_t freeStart = readValue<uint16_t>(data, 6);

    uint16_t freeEnd = readValue<uint16_t>(data, 8);

    if (slotCount == numeric_limits<uint16_t>::max()) {
        return false;
    }

    const size_t requiredSpace =
        SLOT_SIZE + record.size();

    if (requiredSpace >
        static_cast<size_t>(freeEnd - freeStart)) {

        return false;
    }

    // Allocate record data from the end of the page.
    freeEnd = static_cast<uint16_t>(
        freeEnd - record.size()
    );

    memcpy(
        data + freeEnd,
        record.data(),
        record.size()
    );

    // Calculate the slot directory position.
    const size_t slotOffset =
        HEADER_SIZE +
        static_cast<size_t>(slotCount) * SLOT_SIZE;

    const uint16_t recordLength =
        static_cast<uint16_t>(record.size());

    writeValue(data, slotOffset, freeEnd);

    writeValue(
        data,
        slotOffset + sizeof(uint16_t),
        recordLength
    );

    slotId = slotCount;

    ++slotCount;

    freeStart = static_cast<uint16_t>(
        HEADER_SIZE +
        static_cast<size_t>(slotCount) * SLOT_SIZE
    );

    writeValue(data, 4, slotCount);
    writeValue(data, 6, freeStart);
    writeValue(data, 8, freeEnd);

    return true;
}


// ============================================================
// Read Record From Page
// ============================================================

bool StorageManager::readFromPage(
    const Page& page,
    uint16_t slotId,
    vector<uint8_t>& record
) const {

    const uint8_t* data = page.getData();

    if (!validPageHeader(
            data,
            PAGE_MAGIC,
            HEADER_SIZE,
            SLOT_SIZE,
            PAGE_SIZE
        )) {

        return false;
    }

    const uint16_t slotCount =
        readValue<uint16_t>(data, 4);

    if (slotId >= slotCount) {
        return false;
    }

    const size_t slotOffset =
        HEADER_SIZE +
        static_cast<size_t>(slotId) * SLOT_SIZE;

    const uint16_t freeEnd =
        readValue<uint16_t>(data, 8);

    uint16_t offset = 0;
    uint16_t length = 0;

    if (!validRecordBounds(
            data,
            slotOffset,
            freeEnd,
            PAGE_SIZE,
            offset,
            length
        )) {

        return false;
    }

    record.assign(
        data + offset,
        data + offset + length
    );

    return true;
}


// ============================================================
// Update Record In Page
// ============================================================

bool StorageManager::updateInPage(
    Page& page,
    uint16_t slotId,
    const vector<uint8_t>& record
) {

    if (record.empty() ||
        record.size() > numeric_limits<uint16_t>::max()) {

        return false;
    }

    uint8_t* data = page.getData();

    if (!validPageHeader(
            data,
            PAGE_MAGIC,
            HEADER_SIZE,
            SLOT_SIZE,
            PAGE_SIZE
        )) {

        return false;
    }

    const uint16_t slotCount =
        readValue<uint16_t>(data, 4);

    if (slotId >= slotCount) {
        return false;
    }

    const size_t slotOffset =
        HEADER_SIZE +
        static_cast<size_t>(slotId) * SLOT_SIZE;

    const uint16_t freeEnd =
        readValue<uint16_t>(data, 8);

    uint16_t offset = 0;
    uint16_t oldLength = 0;

    if (!validRecordBounds(
            data,
            slotOffset,
            freeEnd,
            PAGE_SIZE,
            offset,
            oldLength
        )) {

        return false;
    }

    // Updates are supported only when the new record fits
    // within the original record allocation.
    if (record.size() > oldLength) {
        return false;
    }

    memcpy(
        data + offset,
        record.data(),
        record.size()
    );

    writeValue(
        data,
        slotOffset + sizeof(uint16_t),
        static_cast<uint16_t>(record.size())
    );

    return true;
}


// ============================================================
// Delete Record From Page
// ============================================================

bool StorageManager::deleteFromPage(
    Page& page,
    uint16_t slotId
) {

    uint8_t* data = page.getData();

    if (!validPageHeader(
            data,
            PAGE_MAGIC,
            HEADER_SIZE,
            SLOT_SIZE,
            PAGE_SIZE
        )) {

        return false;
    }

    const uint16_t slotCount =
        readValue<uint16_t>(data, 4);

    if (slotId >= slotCount) {
        return false;
    }

    const size_t slotOffset =
        HEADER_SIZE +
        static_cast<size_t>(slotId) * SLOT_SIZE;

    const uint16_t freeEnd =
        readValue<uint16_t>(data, 8);

    uint16_t recordOffset = 0;
    uint16_t recordLength = 0;

    if (!validRecordBounds(
            data,
            slotOffset,
            freeEnd,
            PAGE_SIZE,
            recordOffset,
            recordLength
        )) {

        return false;
    }

    // Mark the record as deleted.
    const uint16_t zero = 0;

    writeValue(
        data,
        slotOffset + sizeof(uint16_t),
        zero
    );

    return true;
}


// ============================================================
// Serialize Row
// ============================================================

vector<uint8_t> StorageManager::serializeRow(
    const Row& row
) const {

    vector<uint8_t> result;

    if (row.values.size() > numeric_limits<uint16_t>::max()) {

        throw length_error(
            "Too many values in row"
        );
    }

    const uint16_t valueCount =
        static_cast<uint16_t>(row.values.size());

    auto append = [&result](const void* value, size_t size) {

        const auto* bytes =
            static_cast<const uint8_t*>(value);

        result.insert(
            result.end(),
            bytes,
            bytes + size
        );
    };

    append(&valueCount, sizeof(valueCount));

    for (const Value& value : row.values) {

        const uint8_t type =
            static_cast<uint8_t>(value.index());

        append(&type, sizeof(type));

        if (holds_alternative<int64_t>(value)) {

            const int64_t number = get<int64_t>(value);

            append(&number, sizeof(number));
        }
        else if (holds_alternative<double>(value)) {

            const double number = get<double>(value);

            append(&number, sizeof(number));
        }
        else if (holds_alternative<bool>(value)) {

            const bool boolean = get<bool>(value);

            append(&boolean, sizeof(boolean));
        }
        else {

            const string& text = get<string>(value);

            if (text.size() > numeric_limits<uint32_t>::max()) {

                throw length_error(
                    "String value is too large"
                );
            }

            const uint32_t length =
                static_cast<uint32_t>(text.size());

            append(&length, sizeof(length));

            append(text.data(), text.size());
        }
    }

    return result;
}


// ============================================================
// Deserialize Row
// ============================================================

Row StorageManager::deserializeRow(
    const vector<uint8_t>& data
) const {

    Row row;

    size_t offset = 0;

    auto require = [&data, &offset](size_t size) {

        if (offset > data.size() ||
            size > data.size() - offset) {

            throw runtime_error(
                "Corrupted record data"
            );
        }
    };

    auto read = [&data, &offset, &require](
        void* destination,
        size_t size
    ) {

        require(size);

        memcpy(
            destination,
            data.data() + offset,
            size
        );

        offset += size;
    };

    uint16_t valueCount = 0;

    read(&valueCount, sizeof(valueCount));

    row.values.reserve(valueCount);

    for (uint16_t i = 0; i < valueCount; ++i) {

        uint8_t type = 0;

        read(&type, sizeof(type));

        switch (type) {

        case 0: {

            int64_t value = 0;

            read(&value, sizeof(value));

            row.values.emplace_back(value);

            break;
        }

        case 1: {

            double value = 0.0;

            read(&value, sizeof(value));

            row.values.emplace_back(value);

            break;
        }

        case 2: {

            bool value = false;

            read(&value, sizeof(value));

            row.values.emplace_back(value);

            break;
        }

        case 3: {

            uint32_t length = 0;

            read(&length, sizeof(length));

            require(length);

            string value(
                reinterpret_cast<const char*>(
                    data.data() + offset
                ),
                length
            );

            offset += length;

            row.values.emplace_back(move(value));

            break;
        }

        default:

            throw runtime_error(
                "Invalid serialized value type"
            );
        }
    }

    if (offset != data.size()) {

        throw runtime_error(
            "Unexpected trailing record data"
        );
    }

    return row;
}


// ============================================================
// Insert Record
// ============================================================

RID StorageManager::insertRecord(const Row& row) {

    const vector<uint8_t> record = serializeRow(row);

    for (PageId pageId : heapPages_) {

        auto guard = bufferPoolManager_.fetchPage(pageId);

        if (!guard) {

            throw runtime_error(
                "Unable to fetch heap page"
            );
        }

        uint16_t slotId = 0;

        if (insertIntoPage(*guard, record, slotId)) {

            guard.markDirty();

            return {pageId, slotId};
        }
    }

    // No existing heap page has sufficient space.
    const PageId pageId = allocateHeapPage();

    auto guard = bufferPoolManager_.fetchPage(pageId);

    if (!guard) {

        throw runtime_error(
            "Unable to fetch newly allocated heap page"
        );
    }

    uint16_t slotId = 0;

    if (!insertIntoPage(*guard, record, slotId)) {

        throw length_error(
            "Record is too large for an empty database page"
        );
    }

    guard.markDirty();

    return {pageId, slotId};
}


// ============================================================
// Read Record
// ============================================================

bool StorageManager::readRecord(
    const RID& rid,
    Row& row
) {

    auto guard = bufferPoolManager_.fetchPage(rid.pageId);

    if (!guard) {
        return false;
    }

    vector<uint8_t> record;

    if (!readFromPage(*guard, rid.slotId, record)) {
        return false;
    }

    row = deserializeRow(record);

    return true;
}


// ============================================================
// Update Record
// ============================================================

bool StorageManager::updateRecord(
    const RID& rid,
    const Row& row
) {

    const vector<uint8_t> record = serializeRow(row);

    auto guard = bufferPoolManager_.fetchPage(rid.pageId);

    if (!guard) {
        return false;
    }

    if (!updateInPage(*guard, rid.slotId, record)) {
        return false;
    }

    guard.markDirty();

    return true;
}


// ============================================================
// Delete Record
// ============================================================

bool StorageManager::deleteRecord(const RID& rid) {

    auto guard = bufferPoolManager_.fetchPage(rid.pageId);

    if (!guard) {
        return false;
    }

    if (!deleteFromPage(*guard, rid.slotId)) {
        return false;
    }

    guard.markDirty();

    return true;
}


// ============================================================
// Scan Records
// ============================================================

vector<pair<RID, Row>> StorageManager::scanRecords() {

    vector<pair<RID, Row>> records;

    for (PageId pageId : heapPages_) {

        auto guard = bufferPoolManager_.fetchPage(pageId);

        if (!guard) {
            continue;
        }

        const uint8_t* data = guard->getData();

        if (!validPageHeader(
                data,
                PAGE_MAGIC,
                HEADER_SIZE,
                SLOT_SIZE,
                PAGE_SIZE
            )) {

            continue;
        }

        const uint16_t slotCount =
            readValue<uint16_t>(data, 4);

        for (uint16_t slotId = 0; slotId < slotCount; ++slotId) {

            vector<uint8_t> record;

            if (!readFromPage(*guard, slotId, record)) {
                continue;
            }

            records.emplace_back(
                RID{pageId, slotId},
                deserializeRow(record)
            );
        }
    }

    return records;
}


// ============================================================
// Flush
// ============================================================

void StorageManager::flush() {

    bufferPoolManager_.flushAllPages();
}


// ============================================================
// Accessors
// ============================================================

DiskManager& StorageManager::getDiskManager() {

    return diskManager_;
}


BufferPoolManager& StorageManager::getBufferPoolManager() {

    return bufferPoolManager_;
}

} // namespace db
