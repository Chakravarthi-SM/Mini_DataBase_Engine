#pragma once

#include "db/table.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace db {

constexpr std::size_t PAGE_SIZE = 4096;

class Page {
public:
    Page();
    std::vector<std::uint8_t>& data();
    const std::vector<std::uint8_t>& data() const;

private:
    std::vector<std::uint8_t> data_;
};

class StorageManager {
public:
    explicit StorageManager(std::string filePath);

    void save(const std::vector<Table>& tables) const;
    std::vector<Table> load() const;

private:
    std::string filePath_;
};

} // namespace db
