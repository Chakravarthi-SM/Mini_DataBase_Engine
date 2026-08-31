#include "db/table.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace db {

Table::Table(std::string name, std::vector<Column> columns)
    : name_(std::move(name)), columns_(std::move(columns)) {}

const std::string& Table::name() const { return name_; }
const std::vector<Column>& Table::columns() const { return columns_; }
const std::vector<Row>& Table::rows() const { return rows_; }

std::size_t Table::columnIndex(const std::string& column) const {
    for (std::size_t i = 0; i < columns_.size(); ++i)
        if (columns_[i].name == column) return i;
    throw std::runtime_error("Unknown column: " + column);
}

bool Table::sameType(const Value& value, DataType type) {
    switch (type) {
    case DataType::Int: return std::holds_alternative<int64_t>(value);
    case DataType::Double: return std::holds_alternative<double>(value);
    case DataType::Bool: return std::holds_alternative<bool>(value);
    case DataType::Text: return std::holds_alternative<std::string>(value);
    }
    return false;
}

void Table::insert(Row row) {
    if (row.values.size() != columns_.size())
        throw std::runtime_error("Column count does not match schema");

    for (std::size_t i = 0; i < columns_.size(); ++i)
        if (!sameType(row.values[i], columns_[i].type))
            throw std::runtime_error("Value type does not match column: " +
                                     columns_[i].name);

    rows_.push_back(std::move(row));
}

bool Table::compareValues(const Value& lhs, const std::string& op,
                          const Value& rhs) {
    if (lhs.index() != rhs.index())
        throw std::runtime_error("Cannot compare different value types");

    if (std::holds_alternative<int64_t>(lhs)) {
        auto a = std::get<int64_t>(lhs), b = std::get<int64_t>(rhs);
        if (op == "=") return a == b;
        if (op == "!=") return a != b;
        if (op == "<") return a < b;
        if (op == "<=") return a <= b;
        if (op == ">") return a > b;
        if (op == ">=") return a >= b;
    } else if (std::holds_alternative<double>(lhs)) {
        auto a = std::get<double>(lhs), b = std::get<double>(rhs);
        if (op == "=") return std::abs(a - b) < 1e-12;
        if (op == "!=") return std::abs(a - b) >= 1e-12;
        if (op == "<") return a < b;
        if (op == "<=") return a <= b;
        if (op == ">") return a > b;
        if (op == ">=") return a >= b;
    } else if (std::holds_alternative<bool>(lhs)) {
        auto a = std::get<bool>(lhs), b = std::get<bool>(rhs);
        if (op == "=") return a == b;
        if (op == "!=") return a != b;
    } else {
        const auto& a = std::get<std::string>(lhs);
        const auto& b = std::get<std::string>(rhs);
        if (op == "=") return a == b;
        if (op == "!=") return a != b;
        if (op == "<") return a < b;
        if (op == "<=") return a <= b;
        if (op == ">") return a > b;
        if (op == ">=") return a >= b;
    }

    throw std::runtime_error("Unsupported comparison operator: " + op);
}

bool Table::matches(const Row& row, const Condition& condition) const {
    return compareValues(row.values[columnIndex(condition.column)],
                         condition.op, condition.value);
}

std::vector<Row> Table::select(const std::vector<std::string>& projection,
                               const Condition* condition) const {
    std::vector<std::size_t> indices;
    for (const auto& column : projection) indices.push_back(columnIndex(column));

    std::vector<Row> result;
    for (const auto& row : rows_) {
        if (condition && !matches(row, *condition)) continue;

        Row projected;
        for (auto index : indices) projected.values.push_back(row.values[index]);
        result.push_back(std::move(projected));
    }
    return result;
}

std::size_t Table::update(const std::string& column, const Value& value,
                          const Condition* condition) {
    const auto index = columnIndex(column);
    if (!sameType(value, columns_[index].type))
        throw std::runtime_error("Updated value has incorrect type");

    std::size_t count = 0;
    for (auto& row : rows_) {
        if (condition && !matches(row, *condition)) continue;
        row.values[index] = value;
        ++count;
    }
    return count;
}

std::size_t Table::remove(const Condition* condition) {
    std::size_t count = 0;
    std::vector<Row> kept;

    for (auto& row : rows_) {
        if (condition && matches(row, *condition)) {
            ++count;
        } else if (!condition) {
            ++count;
        } else {
            kept.push_back(std::move(row));
        }
    }

    if (condition) rows_ = std::move(kept);
    else rows_.clear();

    return count;
}

} // namespace db
