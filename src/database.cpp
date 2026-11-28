
#include "db/database.hpp"

#include <cstdint>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>

using namespace std;

namespace db {

namespace {

// ============================================================
// Catalog Constants
// ============================================================

constexpr uint32_t CATALOG_MAGIC = 0x4D444243;

constexpr uint32_t CATALOG_VERSION = 1;

constexpr uint32_t MAX_TABLES = 100000;

constexpr uint32_t MAX_COLUMNS = 100000;

constexpr uint32_t MAX_RECORDS = 100000000;

constexpr uint32_t MAX_STRING_LENGTH = 16 * 1024 * 1024;


// ============================================================
// Binary Write
// ============================================================

template <typename T>
void writeBinary(
    ostream& out,
    const T& value
) {

    static_assert(
        is_trivially_copyable<T>::value,
        "Type must be trivially copyable"
    );

    out.write(
        reinterpret_cast<const char*>(&value),
        sizeof(T)
    );

    if (!out) {

        throw runtime_error(
            "Failed to write database catalog"
        );
    }
}


// ============================================================
// Binary Read
// ============================================================

template <typename T>
T readBinary(istream& in) {

    static_assert(
        is_trivially_copyable<T>::value,
        "Type must be trivially copyable"
    );

    T value{};

    in.read(
        reinterpret_cast<char*>(&value),
        sizeof(T)
    );

    if (!in) {

        throw runtime_error(
            "Invalid or incomplete database catalog"
        );
    }

    return value;
}


// ============================================================
// String Write
// ============================================================

void writeString(
    ostream& out,
    const string& value
) {

    if (value.size() > MAX_STRING_LENGTH) {

        throw runtime_error(
            "Catalog string is too large"
        );
    }

    const uint32_t length =
        static_cast<uint32_t>(value.size());

    writeBinary(out, length);

    out.write(
        value.data(),
        static_cast<streamsize>(length)
    );

    if (!out) {

        throw runtime_error(
            "Failed to write catalog string"
        );
    }
}


// ============================================================
// String Read
// ============================================================

string readString(istream& in) {

    const uint32_t length =
        readBinary<uint32_t>(in);

    if (length > MAX_STRING_LENGTH) {

        throw runtime_error(
            "Invalid catalog string length"
        );
    }

    string value(length, '\0');

    in.read(
        value.data(),
        static_cast<streamsize>(length)
    );

    if (!in) {

        throw runtime_error(
            "Failed to read catalog string"
        );
    }

    return value;
}


// ============================================================
// Validate Data Type
// ============================================================

bool isValidDataType(uint8_t type) {

    return type <= static_cast<uint8_t>(
        DataType::Text
    );
}

} // namespace


// ============================================================
// Constructor
// ============================================================

Database::Database(
    const string& filePath,
    size_t bufferPoolSize
)
    : catalogPath_(filePath + ".catalog"),
      storage_(filePath, bufferPoolSize) {

    loadCatalog();
}


// ============================================================
// Table Existence
// ============================================================

bool Database::tableExists(
    const string& tableName
) const {

    return tables_.find(tableName) != tables_.end();
}


// ============================================================
// Get Mutable Table
// ============================================================

Table& Database::getTable(
    const string& tableName
) {

    auto iterator = tables_.find(tableName);

    if (iterator == tables_.end()) {

        throw runtime_error(
            "Table does not exist: " + tableName
        );
    }

    return *iterator->second;
}


// ============================================================
// Get Constant Table
// ============================================================

const Table& Database::getTable(
    const string& tableName
) const {

    auto iterator = tables_.find(tableName);

    if (iterator == tables_.end()) {

        throw runtime_error(
            "Table does not exist: " + tableName
        );
    }

    return *iterator->second;
}


// ============================================================
// SQL Execution Entry Point
// ============================================================

string Database::execute(
    const string& sql
) {

    lock_guard<mutex> lock(databaseMutex_);

    try {

        Command command = parseCommand(sql);

        return visit(
            [this](const auto& cmd) -> string {

                using T = decay_t<decltype(cmd)>;

                if constexpr (
                    is_same_v<T, CreateTableCommand>
                ) {

                    executeCommand(cmd);

                    saveCatalog();

                    return "Table created successfully.";
                }
                else if constexpr (
                    is_same_v<T, InsertCommand>
                ) {

                    executeCommand(cmd);

                    saveCatalog();

                    return "Record inserted successfully.";
                }
                else {

                    return executeCommand(cmd);
                }
            },
            command
        );
    }
    catch (const exception& error) {

        return string("Error: ") + error.what();
    }
}


// ============================================================
// Validate Table Metadata
// ============================================================

void Database::validateCatalogTable(
    const string& tableName,
    const vector<Column>& columns
) const {

    if (tableName.empty()) {

        throw runtime_error(
            "Table name cannot be empty"
        );
    }

    if (columns.empty()) {

        throw runtime_error(
            "A table must contain at least one column"
        );
    }

    for (size_t i = 0; i < columns.size(); ++i) {

        if (columns[i].name.empty()) {

            throw runtime_error(
                "Column name cannot be empty"
            );
        }

        for (size_t j = 0; j < i; ++j) {

            if (
                columns[i].name == columns[j].name
            ) {

                throw runtime_error(
                    "Duplicate column: " + columns[i].name
                );
            }
        }
    }
}


// ============================================================
// CREATE TABLE
// ============================================================

void Database::executeCommand(
    const CreateTableCommand& command
) {

    validateCatalogTable(
        command.name,
        command.columns
    );

    if (tableExists(command.name)) {

        throw runtime_error(
            "Table already exists: " + command.name
        );
    }

    tables_[command.name] = make_unique<Table>(
        command.name,
        command.columns,
        &storage_
    );
}


// ============================================================
// INSERT
// ============================================================

void Database::executeCommand(
    const InsertCommand& command
) {

    Table& table = getTable(command.table);

    table.insert(command.row);
}


// ============================================================
// SELECT
// ============================================================

string Database::executeCommand(
    const SelectCommand& command
) {

    const Table& table = getTable(command.table);

    vector<string> projection = command.projection;

    // SELECT * means all table columns.
    if (
        projection.size() == 1 &&
        projection[0] == "*"
    ) {

        projection.clear();

        for (const Column& column : table.columns()) {

            projection.push_back(column.name);
        }
    }

    const Condition* condition =
        command.hasCondition
            ? &command.condition
            : nullptr;

    vector<Row> rows = table.select(
        projection,
        condition
    );

    ostringstream output;

    // Print column headers.
    for (size_t i = 0; i < projection.size(); ++i) {

        if (i > 0) {
            output << " | ";
        }

        output << projection[i];
    }

    output << '\n';

    // Print separator.
    for (size_t i = 0; i < projection.size(); ++i) {

        output << "----------";
    }

    output << '\n';

    // Print result rows.
    for (const Row& row : rows) {

        for (
            size_t i = 0;
            i < row.values.size();
            ++i
        ) {

            if (i > 0) {
                output << " | ";
            }

            output << valueToString(row.values[i]);
        }

        output << '\n';
    }

    output << rows.size()
           << " row(s) returned.";

    return output.str();
}


// ============================================================
// UPDATE
// ============================================================

string Database::executeCommand(
    const UpdateCommand& command
) {

    Table& table = getTable(command.table);

    const Condition* condition =
        command.hasCondition
            ? &command.condition
            : nullptr;

    const size_t affected = table.update(
        command.column,
        command.value,
        condition
    );

    return to_string(affected) +
           " row(s) updated.";
}


// ============================================================
// DELETE
// ============================================================

string Database::executeCommand(
    const DeleteCommand& command
) {

    Table& table = getTable(command.table);

    const Condition* condition =
        command.hasCondition
            ? &command.condition
            : nullptr;

    const size_t affected = table.remove(condition);

    saveCatalog();

    return to_string(affected) +
           " row(s) deleted.";
}


// ============================================================
// Convert Value to String
// ============================================================

string Database::valueToString(
    const Value& value
) {

    return visit(
        [](const auto& item) -> string {

            using T = decay_t<decltype(item)>;

            if constexpr (is_same_v<T, string>) {

                return item;
            }
            else if constexpr (is_same_v<T, bool>) {

                return item ? "TRUE" : "FALSE";
            }
            else {

                ostringstream output;

                output << setprecision(15) << item;

                return output.str();
            }
        },
        value
    );
}


// ============================================================
// Convert Data Type to String
// ============================================================

string Database::dataTypeToString(
    DataType type
) {

    switch (type) {

    case DataType::Int:
        return "INT";

    case DataType::Double:
        return "DOUBLE";

    case DataType::Bool:
        return "BOOL";

    case DataType::Text:
        return "TEXT";
    }

    throw runtime_error(
        "Unknown column data type"
    );
}


// ============================================================
// Save Catalog
// ============================================================

void Database::saveCatalog() const {

    filesystem::path temporaryPath = catalogPath_;

    temporaryPath += ".tmp";

    ofstream out(
        temporaryPath,
        ios::binary | ios::trunc
    );

    if (!out) {

        throw runtime_error(
            "Cannot create database catalog"
        );
    }

    // Write catalog header.
    writeBinary(out, CATALOG_MAGIC);

    writeBinary(out, CATALOG_VERSION);

    if (tables_.size() > MAX_TABLES) {

        throw runtime_error(
            "Too many tables"
        );
    }

    writeBinary(
        out,
        static_cast<uint32_t>(tables_.size())
    );

    // Serialize each table.
    for (const auto& entry : tables_) {

        const Table& table = *entry.second;

        writeString(
            out,
            table.name()
        );

        if (table.columns().size() > MAX_COLUMNS) {

            throw runtime_error(
                "Too many columns"
            );
        }

        writeBinary(
            out,
            static_cast<uint32_t>(
                table.columns().size()
            )
        );

        // Serialize column definitions.
        for (const Column& column : table.columns()) {

            writeString(
                out,
                column.name
            );

            writeBinary(
                out,
                static_cast<uint8_t>(column.type)
            );
        }

        if (table.recordIds().size() > MAX_RECORDS) {

            throw runtime_error(
                "Too many record identifiers"
            );
        }

        writeBinary(
            out,
            static_cast<uint32_t>(
                table.recordIds().size()
            )
        );

        // Serialize record identifiers.
        for (const RID& rid : table.recordIds()) {

            writeBinary(
                out,
                rid.pageId
            );

            writeBinary(
                out,
                rid.slotId
            );
        }
    }

    // Flush and close the temporary catalog.
    out.flush();

    if (!out) {

        throw runtime_error(
            "Failed to flush database catalog"
        );
    }

    out.close();

    if (!out) {

        throw runtime_error(
            "Failed to close database catalog"
        );
    }

    // Replace the previous catalog.
    error_code error;

    filesystem::rename(
        temporaryPath,
        catalogPath_,
        error
    );

    if (error) {

        // Windows may not replace an existing destination.
        // This fallback is not crash-atomic.
        error_code removeError;

        filesystem::remove(
            catalogPath_,
            removeError
        );

        error.clear();

        filesystem::rename(
            temporaryPath,
            catalogPath_,
            error
        );
    }

    if (error) {

        throw runtime_error(
            "Failed to replace database catalog: " +
            error.message()
        );
    }
}


// ============================================================
// Load Catalog
// ============================================================

void Database::loadCatalog() {

    if (!filesystem::exists(catalogPath_)) {
        return;
    }

    ifstream in(
        catalogPath_,
        ios::binary
    );

    if (!in) {

        throw runtime_error(
            "Cannot open database catalog"
        );
    }

    // Read catalog header.
    const uint32_t magic =
        readBinary<uint32_t>(in);

    const uint32_t version =
        readBinary<uint32_t>(in);

    if (magic != CATALOG_MAGIC) {

        throw runtime_error(
            "Invalid database catalog"
        );
    }

    if (version != CATALOG_VERSION) {

        throw runtime_error(
            "Unsupported database catalog version"
        );
    }

    const uint32_t tableCount =
        readBinary<uint32_t>(in);

    if (tableCount > MAX_TABLES) {

        throw runtime_error(
            "Invalid table count in catalog"
        );
    }

    // Load every table.
    for (
        uint32_t t = 0;
        t < tableCount;
        ++t
    ) {

        string tableName = readString(in);

        const uint32_t columnCount =
            readBinary<uint32_t>(in);

        if (
            columnCount == 0 ||
            columnCount > MAX_COLUMNS
        ) {

            throw runtime_error(
                "Invalid column count in catalog"
            );
        }

        vector<Column> columns;

        columns.reserve(columnCount);

        // Read column definitions.
        for (
            uint32_t c = 0;
            c < columnCount;
            ++c
        ) {

            Column column;

            column.name = readString(in);

            const uint8_t type =
                readBinary<uint8_t>(in);

            if (!isValidDataType(type)) {

                throw runtime_error(
                    "Invalid column type in catalog"
                );
            }

            column.type = static_cast<DataType>(type);

            columns.push_back(
                move(column)
            );
        }

        validateCatalogTable(
            tableName,
            columns
        );

        const uint32_t recordCount =
            readBinary<uint32_t>(in);

        if (recordCount > MAX_RECORDS) {

            throw runtime_error(
                "Invalid record count in catalog"
            );
        }

        vector<RID> recordIds;

        recordIds.reserve(recordCount);

        // Read record identifiers.
        for (
            uint32_t r = 0;
            r < recordCount;
            ++r
        ) {

            RID rid;

            rid.pageId = readBinary<RecordId>(in);

            rid.slotId = readBinary<uint16_t>(in);

            if (rid.pageId == static_cast<RecordId>(-1)) {

                throw runtime_error(
                    "Invalid record page ID in catalog"
                );
            }

            recordIds.push_back(rid);
        }

        if (tables_.find(tableName) != tables_.end()) {

            throw runtime_error(
                "Duplicate table in catalog: " + tableName
            );
        }

        auto table = make_unique<Table>(
            tableName,
            move(columns),
            &storage_
        );

        table->restoreRecordIds(recordIds);

        tables_[tableName] = move(table);
    }

    // Reject unexpected trailing data.
    char extraByte;

    if (in.read(&extraByte, 1)) {

        throw runtime_error(
            "Unexpected trailing data in catalog"
        );
    }

    if (!in.eof()) {

        throw runtime_error(
            "Error while reading database catalog"
        );
    }
}


// ============================================================
// Flush Database
// ============================================================

void Database::flush() {

    lock_guard<mutex> lock(databaseMutex_);

    saveCatalog();

    storage_.flush();
}

} // namespace db
