#include "db/database.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>

int main() {
    const std::string path = "test_minidb.data";
    std::filesystem::remove(path);

    db::Database db(path);

    db.execute("CREATE TABLE users (id INT, name TEXT, age INT);");
    db.execute("INSERT INTO users VALUES (1, 'Alice', 21);");
    db.execute("INSERT INTO users VALUES (2, 'Bob', 24);");

    auto result = db.execute("SELECT * FROM users;");
    assert(result.rows.size() == 2);
    assert(result.columns.size() == 3);

    result = db.execute(
        "SELECT name, age FROM users WHERE age > 21;");
    assert(result.rows.size() == 1);
    assert(std::get<std::string>(result.rows[0].values[0]) == "Bob");

    result = db.execute(
        "UPDATE users SET age = 25 WHERE id = 2;");
    assert(result.affectedRows == 1);

    result = db.execute(
        "DELETE FROM users WHERE id = 1;");
    assert(result.affectedRows == 1);

    db::Database restored(path);
    result = restored.execute("SELECT * FROM users;");
    assert(result.rows.size() == 1);
    assert(std::get<int64_t>(result.rows[0].values[0]) == 2);
    assert(std::get<int64_t>(result.rows[0].values[2]) == 25);

    std::filesystem::remove(path);

    std::cout << "All MiniDB tests passed.\n";
}
