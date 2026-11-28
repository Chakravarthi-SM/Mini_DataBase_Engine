
#include "db/page.hpp"

using namespace std;

namespace db {

Page::Page()
    : pageId_(INVALID_PAGE_ID) {

    data_.fill(0);
}

PageId Page::getPageId() const {

    return pageId_;
}

void Page::setPageId(PageId pageId) {

    pageId_ = pageId;
}

uint8_t* Page::getData() {

    return data_.data();
}

const uint8_t* Page::getData() const {

    return data_.data();
}

size_t Page::getSize() const {

    return PAGE_SIZE;
}

void Page::reset() {

    pageId_ = INVALID_PAGE_ID;

    data_.fill(0);
}

} // namespace db
