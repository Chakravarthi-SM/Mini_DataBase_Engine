
#include "db/table.hpp"
#include "db/storage.hpp"

#include <cmath>
#include <stdexcept>
#include <type_traits>
#include <utility>

using namespace std;

namespace db {

// ============================================================
// Constructor
// ============================================================

Table::Table(
    string name,
    vector<Column> columns,
    StorageManager* storage
)
    : name_(move(name)),
      columns_(move(columns)),
      storage_(storage) {

    if (name_.empty()) {
        throw invalid_argument("Table name cannot be empty");
    }

    if (columns_.empty()) {
        throw invalid_argument(
            "Table must contain at least one column"
        );
    }
}


// ============================================================
// Attach Storage Manager
// ============================================================

void Table::attachStorage(StorageManager* storage) {

    if (storage == nullptr) {
        throw invalid_argument(
            "Storage manager cannot be null"
        );
    }

    storage_ = storage;
}


// ============================================================
// Accessors
// ============================================================

const string& Table::name() const {
    return name_;
}


const vector<Column>& Table::columns() const {
    return columns_;
}


const vector<RID>& Table::recordIds() const {
    return recordIds_;
}


// ============================================================
// Restore Record IDs
// ============================================================

void Table::restoreRecordIds(const vector<RID>& ids) {
    recordIds_ = ids;
}


// ============================================================
// Column Lookup
// ============================================================

size_t Table::columnIndex(const string& column) const {

    for (size_t i = 0; i < columns_.size(); ++i) {

        if (columns_[i].name == column) {
            return i;
        }
    }

    throw runtime_error("Unknown column: " + column);
}


// ============================================================
// Type Validation
// ============================================================

bool Table::sameType(
    const Value& value,
    DataType type
) {

    switch (type) {

    case DataType::Int:
        return holds_alternative<int64_t>(value);

    case DataType::Double:
        return holds_alternative<double>(value);

    case DataType::Bool:
        return holds_alternative<bool>(value);

    case DataType::Text:
        return holds_alternative<string>(value);
    }

    return false;
}


// ============================================================
// Row Validation
// ============================================================

void Table::validateRow(const Row& row) const {

    if (row.values.size() != columns_.size()) {

        throw runtime_error(
            "Column count does not match table schema"
        );
    }

    for (size_t i = 0; i < columns_.size(); ++i) {

        if (!sameType(row.values[i], columns_[i].type)) {

            throw runtime_error(
                "Value type does not match column: " +
                columns_[i].name
            );
        }
    }
}


// ============================================================
// INSERT
// ============================================================

void Table::insert(Row row) {

    if (storage_ == nullptr) {

        throw runtime_error(
            "Storage manager is not attached to table"
        );
    }

    validateRow(row);

    RID rid = storage_->insertRecord(row);

    recordIds_.push_back(rid);
}


// ============================================================
// Value Comparison
// Supports INT <-> DOUBLE comparisons using std::visit.
// TEXT and BOOL retain their own comparison rules.
// ============================================================

bool Table::compareValues(
    const Value& lhs,
    const string& op,
    const Value& rhs
) {

    return visit(
        [&op](const auto& left, const auto& right) -> bool {

            using LeftType = decay_t<decltype(left)>;
            using RightType = decay_t<decltype(right)>;

            constexpr bool leftIsNumeric =
                is_same_v<LeftType, int64_t> ||
                is_same_v<LeftType, double>;

            constexpr bool rightIsNumeric =
                is_same_v<RightType, int64_t> ||
                is_same_v<RightType, double>;

            // ------------------------------------------------
            // Numeric comparisons: INT, DOUBLE or INT <-> DOUBLE
            // ------------------------------------------------

            if constexpr (leftIsNumeric && rightIsNumeric) {

                const long double a =
                    static_cast<long double>(left);

                const long double b =
                    static_cast<long double>(right);

                if (op == "=")  return a == b;
                if (op == "!=") return a != b;
                if (op == "<")  return a < b;
                if (op == "<=") return a <= b;
                if (op == ">")  return a > b;
                if (op == ">=") return a >= b;
            }

            // ------------------------------------------------
            // Same-type comparisons
            // ------------------------------------------------

            else if constexpr (is_same_v<LeftType, RightType>) {

                // Boolean comparisons
                if constexpr (is_same_v<LeftType, bool>) {

                    if (op == "=")  return left == right;
                    if (op == "!=") return left != right;
                }

                // String comparisons
                else if constexpr (
                    is_same_v<LeftType, string>
                ) {

                    if (op == "=")  return left == right;
                    if (op == "!=") return left != right;
                    if (op == "<")  return left < right;
                    if (op == "<=") return left <= right;
                    if (op == ">")  return left > right;
                    if (op == ">=") return left >= right;
                }
            }

            // ------------------------------------------------
            // Invalid or unsupported comparison
            // ------------------------------------------------

            throw runtime_error(
                "Cannot compare incompatible value types "
                "or unsupported comparison operator: " + op
            );
        },
        lhs,
        rhs
    );
}


// ============================================================
// Condition Matching
// Allows compatible numeric types in WHERE conditions.
// ============================================================

bool Table::matches(
    const Row& row,
    const Condition& condition
) const {

    const size_t index = columnIndex(condition.column);

    const DataType columnType = columns_[index].type;

    const bool columnIsNumeric =
        columnType == DataType::Int ||
        columnType == DataType::Double;

    const bool conditionIsNumeric =
        holds_alternative<int64_t>(condition.value) ||
        holds_alternative<double>(condition.value);

    // Exact type match is required except for INT/DOUBLE.
    if (!sameType(condition.value, columnType) &&
        !(columnIsNumeric && conditionIsNumeric)) {

        throw runtime_error(
            "Condition value has incompatible type for column: " +
            condition.column
        );
    }

    return compareValues(
        row.values[index],
        condition.op,
        condition.value
    );
}


// ============================================================
// SELECT
// ============================================================

vector<Row> Table::select(
    const vector<string>& projection,
    const Condition* condition
) const {

    if (storage_ == nullptr) {

        throw runtime_error(
            "Storage manager is not attached to table"
        );
    }

    vector<size_t> indices;

    for (const string& column : projection) {
        indices.push_back(columnIndex(column));
    }

    vector<Row> result;

    for (const RID& rid : recordIds_) {

        Row row;

        if (!storage_->readRecord(rid, row)) {
            continue;
        }

        if (condition && !matches(row, *condition)) {
            continue;
        }

        Row projectedRow;

        for (size_t index : indices) {

            projectedRow.values.push_back(
                row.values[index]
            );
        }

        result.push_back(move(projectedRow));
    }

    return result;
}


// ============================================================
// UPDATE
// ============================================================

size_t Table::update(
    const string& column,
    const Value& value,
    const Condition* condition
) {

    if (storage_ == nullptr) {

        throw runtime_error(
            "Storage manager is not attached to table"
        );
    }

    const size_t index = columnIndex(column);

    if (!sameType(value, columns_[index].type)) {

        throw runtime_error(
            "Updated value has incorrect type for column: " +
            column
        );
    }

    size_t affectedRows = 0;

    for (const RID& rid : recordIds_) {

        Row row;

        if (!storage_->readRecord(rid, row)) {
            continue;
        }

        if (condition && !matches(row, *condition)) {
            continue;
        }

        row.values[index] = value;

        if (!storage_->updateRecord(rid, row)) {

            throw runtime_error(
                "Failed to update record in storage"
            );
        }

        ++affectedRows;
    }

    return affectedRows;
}


// ============================================================
// DELETE
// ============================================================

size_t Table::remove(const Condition* condition) {

    if (storage_ == nullptr) {

        throw runtime_error(
            "Storage manager is not attached to table"
        );
    }

    size_t affectedRows = 0;

    vector<RID> remainingRecords;

    remainingRecords.reserve(recordIds_.size());

    for (const RID& rid : recordIds_) {

        Row row;

        if (!storage_->readRecord(rid, row)) {
            continue;
        }

        const bool shouldDelete =
            condition == nullptr ||
            matches(row, *condition);

        if (shouldDelete) {

            if (!storage_->deleteRecord(rid)) {

                throw runtime_error(
                    "Failed to delete record from storage"
                );
            }

            ++affectedRows;
        }
        else {

            remainingRecords.push_back(rid);
        }
    }

    recordIds_ = move(remainingRecords);

    return affectedRows;
}

} // namespace db
