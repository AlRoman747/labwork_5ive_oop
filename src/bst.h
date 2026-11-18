#pragma once

#include <memory>
#include <cstddef>
#include "document.h"

class Criterion;
class Selection;

class Node
{
private:
    std::shared_ptr<Document> document_;
    std::unique_ptr<Node> left_;
    std::unique_ptr<Node> right_;
    explicit Node(std::shared_ptr<Document> document);
    friend class BST;
};

class BST
{
private:
    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;

public:
    BST() = default;
    ~BST() = default;
    BST(const BST &) = delete;
    BST &operator=(const BST &) = delete;
    BST(BST &&other) noexcept;
    BST &operator=(BST &&other) noexcept;
    bool insert(const Document &document);
    std::weak_ptr<Document> find(const Document &reference) const;
    bool remove(const Document &reference);
    std::size_t size() const;
    std::size_t height() const;
    Selection traverse(const Criterion &criterion) const;
};