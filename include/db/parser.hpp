#pragma once

#include "db/table.hpp"

#include <string>
#include <variant>
#include <vector>

namespace db {

struct CreateTableCommand {
    std::string name;
    std::vector<Column> columns;
};

struct InsertCommand {
    std::string table;
    Row row;
};

struct SelectCommand {
    std::string table;
    std::vector<std::string> projection;
    bool hasCondition{false};
    Condition condition;
};

struct UpdateCommand {
    std::string table;
    std::string column;
    Value value;
    bool hasCondition{false};
    Condition condition;
};

struct DeleteCommand {
    std::string table;
    bool hasCondition{false};
    Condition condition;
};

using Command = std::variant<CreateTableCommand, InsertCommand, SelectCommand,
                             UpdateCommand, DeleteCommand>;

Command parseCommand(const std::string& input);

} // namespace db
