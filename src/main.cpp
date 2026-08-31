#include "db/database.hpp"

#include <iostream>
#include <string>
#include <type_traits>

namespace {

std::string valueToString(const db::Value& value) {
    return std::visit([](const auto& item) -> std::string {
        using T = std::decay_t<decltype(item)>;

        if constexpr (std::is_same_v<T, std::string>)
            return item;
        else if constexpr (std::is_same_v<T, bool>)
            return item ? "true" : "false";
        else
            return std::to_string(item);
    }, value);
}

} // namespace

int main() {
    db::Database database("minidb.data");

    std::cout << "MiniDB - C++17 Mini Database Engine\n";
    std::cout << "Type EXIT to quit.\n\n";

    std::string line;
    while (std::cout << "MiniDB> " && std::getline(std::cin, line)) {
        if (line == "EXIT" || line == "exit") break;

        try {
            const auto result = database.execute(line);

            if (!result.rows.empty()) {
                for (std::size_t i = 0; i < result.columns.size(); ++i) {
                    if (i) std::cout << " | ";
                    std::cout << result.columns[i];
                }
                std::cout << '\n';

                for (const auto& row : result.rows) {
                    for (std::size_t i = 0; i < row.values.size(); ++i) {
                        if (i) std::cout << " | ";
                        std::cout << valueToString(row.values[i]);
                    }
                    std::cout << '\n';
                }
            }

            std::cout << result.message << '\n';
        } catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << '\n';
        }
    }
}
