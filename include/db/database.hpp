#pragma once

#include "db/parser.hpp"

#include <string>
#include <vector>

namespace db {

struct QueryResult {
    std::vector<std::string> columns;
    std::vector<Row> rows;
    std::size_t affectedRows{0};
    std::string message;
};

class Database {
public:
    explicit Database(std::string storagePath = "minidb.data");

    QueryResult execute(const std::string& sql);
    void save();
    void load();

private:
    Table& createTable(const std::string& name, std::vector<Column> columns);
    Table& table(const std::string& name);

    std::vector<Table> tables_;
    std::string storagePath_;
};

} // namespace db
