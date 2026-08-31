#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace db {

enum class DataType { Int, Double, Bool, Text };
using Value = std::variant<int64_t, double, bool, std::string>;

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

class Table {
public:
    Table() = default;
    Table(std::string name, std::vector<Column> columns);

    const std::string& name() const;
    const std::vector<Column>& columns() const;
    const std::vector<Row>& rows() const;

    void insert(Row row);

    std::vector<Row> select(
        const std::vector<std::string>& projection,
        const Condition* condition = nullptr) const;

    std::size_t update(
        const std::string& column,
        const Value& value,
        const Condition* condition = nullptr);

    std::size_t remove(const Condition* condition = nullptr);

private:
    std::size_t columnIndex(const std::string& column) const;
    bool matches(const Row& row, const Condition& condition) const;
    static bool compareValues(const Value& lhs, const std::string& op,
                              const Value& rhs);
    static bool sameType(const Value& value, DataType type);

    std::string name_;
    std::vector<Column> columns_;
    std::vector<Row> rows_;
};

} // namespace db
