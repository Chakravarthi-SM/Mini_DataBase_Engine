
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace db {

constexpr std::size_t PAGE_SIZE = 4096;

using PageId = std::uint64_t;

constexpr PageId INVALID_PAGE_ID = UINT64_MAX;

class Page {
public:
    Page();

    PageId getPageId() const;

    void setPageId(PageId pageId);

    std::uint8_t* getData();

    const std::uint8_t* getData() const;

    std::size_t getSize() const;

    void reset();

private:
    PageId pageId_;

    std::array<std::uint8_t, PAGE_SIZE> data_;
};

} // namespace db
