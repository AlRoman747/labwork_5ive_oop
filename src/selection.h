#pragma once
#include <memory>
#include <cstddef>
#include "document.h"

class Selection
{
private:
    std::unique_ptr<std::weak_ptr<Document>[]> documents_;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;

public:
    Selection() = default;
    ~Selection() = default;
    Selection(const Selection &other);
    Selection &operator=(Selection &&other) noexcept;
    Selection &operator=(const Selection &other);
    Selection(Selection &&other) noexcept;
    void pushBack(const std::shared_ptr<Document> &document);
    const std::weak_ptr<Document> &operator[](std::size_t index) const;
    std::size_t size() const;
    std::size_t capacity() const;
    bool empty() const;
};
