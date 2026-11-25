#include <iostream>
#include "selection.h"

#include <utility>
#include <stdexcept>

Selection::Selection(const Selection &other) : size_(other.size_), capacity_(other.capacity_)
{
    if (capacity_ > 0)
    {
        documents_ = std::make_unique<std::weak_ptr<Document>[]>(capacity_);
        for (std::size_t i = 0; i < size_; ++i)
            documents_[i] = other.documents_[i];
    }
}

Selection::Selection(Selection &&other) noexcept : documents_(std::move(other.documents_)), size_(std::exchange(other.size_, 0)), capacity_(std::exchange(other.capacity_, 0)) {}

Selection &Selection::operator=(const Selection &other)
{
    if (this != &other)
    {
        Selection copy(other);
        *this = std::move(copy);
    }

    return *this;
}

Selection &Selection::operator=(Selection &&other) noexcept
{
    if (this != &other)
    {
        documents_ = std::move(other.documents_);
        size_ = std::exchange(other.size_, 0);
        capacity_ = std::exchange(other.capacity_, 0);
    }
    return *this;
}

void Selection::pushBack(const std::shared_ptr<Document> &document)
{
    if (size_ == capacity_)
    {
        std::size_t newCapacity = (capacity_ == 0) ? 1 : capacity_ * 2;

        auto newDocuments = std::make_unique<std::weak_ptr<Document>[]>(newCapacity);

        for (std::size_t i = 0; i < size_; ++i)
            newDocuments[i] = std::move(documents_[i]);

        documents_ = std::move(newDocuments);
        capacity_ = newCapacity;
    }

    documents_[size_] = document;
    ++size_;
}

const std::weak_ptr<Document> &Selection::operator[](std::size_t index) const
{
    if (index >= size_)
        throw std::out_of_range("Selection index out of range");
    return documents_[index];
}

std::size_t Selection::size() const { return size_; }

std::size_t Selection::capacity() const { return capacity_; }

bool Selection::empty() const { return size_ == 0; }
