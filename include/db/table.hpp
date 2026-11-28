
#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace db {

class StorageManager;

using RecordId = std::uint64_t;

enum class DataType {
    Int,
    Double,
    Bool,
    Text
};

using Value = std::variant<
    std::int64_t,
    double,
    bool,
    std::string
>;

struct Column {
    std::string name;
    DataType type;
};

struct Row {
    std::vector<Value> values;
};

struct Condition {
    std::string column;
    std::string op;
    Value value;
};

struct RID {
    RecordId pageId = static_cast<RecordId>(-1);
    std::uint16_t slotId = 0;

    bool operator==(const RID& other) const {
        return pageId == other.pageId &&
               slotId == other.slotId;
    }
};

class Table {
public:

    Table() = default;

    Table(
        std::string name,
        std::vector<Column> columns,
        StorageManager* storage = nullptr
    );

    void attachStorage(StorageManager* storage);

    const std::string& name() const;

    const std::vector<Column>& columns() const;

    const std::vector<RID>& recordIds() const;

    void restoreRecordIds(const std::vector<RID>& ids);

    void insert(Row row);

    std::vector<Row> select(
        const std::vector<std::string>& projection,
        const Condition* condition = nullptr
    ) const;

    std::size_t update(
        const std::string& column,
        const Value& value,
        const Condition* condition = nullptr
    );

    std::size_t remove(
        const Condition* condition = nullptr
    );

private:

    std::size_t columnIndex(const std::string& column) const;

    bool matches(
        const Row& row,
        const Condition& condition
    ) const;

    static bool compareValues(
        const Value& lhs,
        const std::string& op,
        const Value& rhs
    );

    static bool sameType(
        const Value& value,
        DataType type
    );

    void validateRow(const Row& row) const;

    std::string name_;

    std::vector<Column> columns_;

    std::vector<RID> recordIds_;

    StorageManager* storage_ = nullptr;
};

} // namespace db
