#include "db/storage.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace db {

Page::Page() : data_(PAGE_SIZE, 0) {}
std::vector<std::uint8_t>& Page::data() { return data_; }
const std::vector<std::uint8_t>& Page::data() const { return data_; }

StorageManager::StorageManager(std::string filePath)
    : filePath_(std::move(filePath)) {}

void StorageManager::save(const std::vector<Table>& tables) const {
    std::ofstream out(filePath_, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Cannot open database file");

    const std::uint32_t tableCount = static_cast<std::uint32_t>(tables.size());
    out.write(reinterpret_cast<const char*>(&tableCount), sizeof(tableCount));

    for (const auto& table : tables) {
        const std::uint32_t nameSize = static_cast<std::uint32_t>(table.name().size());
        out.write(reinterpret_cast<const char*>(&nameSize), sizeof(nameSize));
        out.write(table.name().data(), nameSize);

        const std::uint32_t columnCount =
            static_cast<std::uint32_t>(table.columns().size());
        out.write(reinterpret_cast<const char*>(&columnCount), sizeof(columnCount));

        for (const auto& column : table.columns()) {
            const std::uint32_t size = static_cast<std::uint32_t>(column.name.size());
            out.write(reinterpret_cast<const char*>(&size), sizeof(size));
            out.write(column.name.data(), size);

            const auto type = static_cast<std::uint8_t>(column.type);
            out.write(reinterpret_cast<const char*>(&type), sizeof(type));
        }

        const std::uint64_t rowCount = static_cast<std::uint64_t>(table.rows().size());
        out.write(reinterpret_cast<const char*>(&rowCount), sizeof(rowCount));

        for (const auto& row : table.rows()) {
            for (const auto& value : row.values) {
                const auto type = static_cast<std::uint8_t>(value.index());
                out.write(reinterpret_cast<const char*>(&type), sizeof(type));

                if (std::holds_alternative<int64_t>(value)) {
                    const auto v = std::get<int64_t>(value);
                    out.write(reinterpret_cast<const char*>(&v), sizeof(v));
                } else if (std::holds_alternative<double>(value)) {
                    const auto v = std::get<double>(value);
                    out.write(reinterpret_cast<const char*>(&v), sizeof(v));
                } else if (std::holds_alternative<bool>(value)) {
                    const auto v = std::get<bool>(value);
                    out.write(reinterpret_cast<const char*>(&v), sizeof(v));
                } else {
                    const auto& v = std::get<std::string>(value);
                    const std::uint32_t size = static_cast<std::uint32_t>(v.size());
                    out.write(reinterpret_cast<const char*>(&size), sizeof(size));
                    out.write(v.data(), size);
                }
            }
        }
    }
}

std::vector<Table> StorageManager::load() const {
    if (!std::filesystem::exists(filePath_)) return {};

    std::ifstream in(filePath_, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open database file");

    auto read = [&](auto& value) {
        in.read(reinterpret_cast<char*>(&value), sizeof(value));
        if (!in) throw std::runtime_error("Corrupted database file");
    };

    std::uint32_t tableCount = 0;
    read(tableCount);

    std::vector<Table> tables;
    for (std::uint32_t t = 0; t < tableCount; ++t) {
        std::uint32_t nameSize = 0;
        read(nameSize);
        std::string tableName(nameSize, '\0');
        in.read(tableName.data(), nameSize);

        std::uint32_t columnCount = 0;
        read(columnCount);
        std::vector<Column> columns;

        for (std::uint32_t c = 0; c < columnCount; ++c) {
            std::uint32_t size = 0;
            read(size);
            std::string name(size, '\0');
            in.read(name.data(), size);

            std::uint8_t type = 0;
            read(type);
            columns.push_back({std::move(name), static_cast<DataType>(type)});
        }

        Table table(tableName, columns);

        std::uint64_t rowCount = 0;
        read(rowCount);

        for (std::uint64_t r = 0; r < rowCount; ++r) {
            Row row;
            for (std::size_t c = 0; c < columns.size(); ++c) {
                std::uint8_t type = 0;
                read(type);

                switch (type) {
                case 0: {
                    int64_t v; read(v); row.values.emplace_back(v); break;
                }
                case 1: {
                    double v; read(v); row.values.emplace_back(v); break;
                }
                case 2: {
                    bool v; read(v); row.values.emplace_back(v); break;
                }
                case 3: {
                    std::uint32_t size = 0; read(size);
                    std::string v(size, '\0');
                    in.read(v.data(), size);
                    row.values.emplace_back(std::move(v));
                    break;
                }
                default:
                    throw std::runtime_error("Invalid value type");
                }
            }
            table.insert(std::move(row));
        }

        tables.push_back(std::move(table));
    }
    return tables;
}

} // namespace db
