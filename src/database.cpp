#include "db/database.hpp"
#include "db/storage.hpp"

#include <stdexcept>
#include <type_traits>
#include <utility>

namespace db {

Database::Database(std::string storagePath)
    : storagePath_(std::move(storagePath)) {
    load();
}

Table& Database::createTable(const std::string& name,
                             std::vector<Column> columns) {
    for (auto& t : tables_)
        if (t.name() == name)
            throw std::runtime_error("Table already exists: " + name);

    tables_.emplace_back(name, std::move(columns));
    return tables_.back();
}

Table& Database::table(const std::string& name) {
    for (auto& t : tables_)
        if (t.name() == name) return t;

    throw std::runtime_error("Table not found: " + name);
}

QueryResult Database::execute(const std::string& sql) {
    const auto command = parseCommand(sql);
    QueryResult result;

    std::visit([&](const auto& cmd) {
        using T = std::decay_t<decltype(cmd)>;

        if constexpr (std::is_same_v<T, CreateTableCommand>) {
            createTable(cmd.name, cmd.columns);
            result.message = "Table created.";
            save();
        } else if constexpr (std::is_same_v<T, InsertCommand>) {
            table(cmd.table).insert(cmd.row);
            result.affectedRows = 1;
            result.message = "1 row inserted.";
            save();
        } else if constexpr (std::is_same_v<T, SelectCommand>) {
            auto& target = table(cmd.table);
            std::vector<std::string> projection = cmd.projection;

            if (projection.size() == 1 && projection[0] == "*") {
                for (const auto& column : target.columns()) {
                    result.columns.push_back(column.name);
                    projection.push_back(column.name);
                }
                projection.erase(projection.begin());
            } else {
                result.columns = projection;
            }

            result.rows = target.select(
                projection, cmd.hasCondition ? &cmd.condition : nullptr);
            result.affectedRows = result.rows.size();
            result.message = "Query executed.";
        } else if constexpr (std::is_same_v<T, UpdateCommand>) {
            result.affectedRows = table(cmd.table).update(
                cmd.column, cmd.value,
                cmd.hasCondition ? &cmd.condition : nullptr);
            result.message = "Rows updated.";
            save();
        } else if constexpr (std::is_same_v<T, DeleteCommand>) {
            result.affectedRows = table(cmd.table).remove(
                cmd.hasCondition ? &cmd.condition : nullptr);
            result.message = "Rows deleted.";
            save();
        }
    }, command);

    return result;
}

void Database::save() {
    StorageManager(storagePath_).save(tables_);
}

void Database::load() {
    StorageManager storage(storagePath_);
    tables_ = storage.load();
}

} // namespace db
