
#pragma once

#include "db/parser.hpp"
#include "db/storage.hpp"
#include "db/table.hpp"

#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>

namespace db {

class Database {
public:
    explicit Database(
        const std::string& filePath,
        std::size_t bufferPoolSize = 64
    );

    Database(const Database&) = delete;

    Database& operator=(const Database&) = delete;

    std::string execute(const std::string& sql);

    bool tableExists(const std::string& tableName) const;

    Table& getTable(const std::string& tableName);

    const Table& getTable(const std::string& tableName) const;

    void flush();

private:
    void executeCommand(const CreateTableCommand& command);

    void executeCommand(const InsertCommand& command);

    std::string executeCommand(const SelectCommand& command);

    std::string executeCommand(const UpdateCommand& command);

    std::string executeCommand(const DeleteCommand& command);

    void loadCatalog();

    void saveCatalog() const;

    static std::string valueToString(const Value& value);

    static std::string dataTypeToString(DataType type);

    void validateCatalogTable(
        const std::string& tableName,
        const std::vector<Column>& columns
    ) const;

    std::filesystem::path catalogPath_;

    StorageManager storage_;

    std::map<std::string, std::unique_ptr<Table>> tables_;

    mutable std::mutex databaseMutex_;
};

} // namespace db
