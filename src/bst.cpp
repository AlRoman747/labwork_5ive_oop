#include <iostream>
#include "bst.h"
#include "criterion.h"
#include "selection.h"

#include <algorithm>
#include <utility>
#include <vector>

Node::Node(std::shared_ptr<Document> document) : document_(std::move(document)) {}
BST::BST(BST &&other) noexcept : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)) {}

BST &BST::operator=(BST &&other) noexcept
{
    if (this != &other)
    {
        root_ = std::move(other.root_);
        size_ = std::exchange(other.size_, 0);
    }

    return *this;
}

bool BST::insert(const Document &document)
{
    std::unique_ptr<Node> *current = &root_;
    while (*current)
    {
        if (document < *(*current)->document_)
            current = &((*current)->left_);
        else if (*(*current)->document_ < document)
            current = &((*current)->right_);
        else
            return false;
    }
    auto newDocument = std::make_shared<Document>(document);
    *current = std::make_unique<Node>(std::move(newDocument));
    ++size_;
    return true;
}

std::weak_ptr<Document> BST::find(const Document &reference) const
{
    const Node *current = root_.get();
    while (current != nullptr)
    {
        if (reference < *current->document_)
            current = current->left_.get();
        else if (*current->document_ < reference)
            current = current->right_.get();
        else
            return current->document_;
    }

    return {};
}

bool BST::remove(const Document &reference)
{
    std::unique_ptr<Node> *current = &root_;
    while (*current)
    {
        if (reference < *(*current)->document_)
            current = &((*current)->left_);
        else if (*(*current)->document_ < reference)
            current = &((*current)->right_);
        else
            break;
    }

    if (!*current)
        return false;
    auto removed = std::move(*current);
    if (!removed->left_)
        *current = std::move(removed->right_);
    else if (!removed->right_)
        *current = std::move(removed->left_);
    else
    {
        std::unique_ptr<Node> *successorLink = &removed->right_;
        while ((*successorLink)->left_)
            successorLink = &((*successorLink)->left_);
        auto successor = std::move(*successorLink);
        *successorLink = std::move(successor->right_);
        successor->left_ = std::move(removed->left_);
        successor->right_ = std::move(removed->right_);

        *current = std::move(successor);
    }

    --size_;

    return true;
}

std::size_t BST::size() const { return size_; }

std::size_t BST::height() const
{
    if (!root_)
        return 0;

    std::size_t maxHeight = 0;
    std::vector<std::pair<const Node *, std::size_t>> stack;
    stack.push_back({root_.get(), 1});
    while (!stack.empty())
    {
        auto [current, depth] = stack.back();
        stack.pop_back();
        maxHeight = std::max(maxHeight, depth);
        if (current->left_)
            stack.push_back({current->left_.get(), depth + 1});
        if (current->right_)
            stack.push_back({current->right_.get(), depth + 1});
    }
    return maxHeight;
}

Selection BST::traverse(const Criterion &criterion) const
{
    Selection result;
    std::vector<const Node *> stack;
    const Node *current = root_.get();
    while (current != nullptr || !stack.empty())
    {
        while (current != nullptr)
        {
            stack.push_back(current);
            current = current->left_.get();
        }
        current = stack.back();
        stack.pop_back();
        if (criterion.matches(*current->document_))
            result.pushBack(current->document_);
        current = current->right_.get();
    }
    return result;
}