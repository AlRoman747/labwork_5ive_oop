#include "bst.h"
#include "criterion.h"
#include "selection.h"

#include <utility>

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
    const Node *cur = root_.get();
    while (cur != nullptr)
    {
        if (reference < *cur->document_)
            cur = cur->left_.get();
        else if (*cur->document_ < reference)
            cur = cur->right_.get();
        else
            return cur->document_;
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
    Node &node = **current;
    if (!node.left_)
        *current = std::move(node.right_);
    else if (!node.right_)
        *current = std::move(node.left_);
    else
    {
        std::unique_ptr<Node> *successorLink = &node.right_;
        while ((*successorLink)->left_)
            successorLink = &((*successorLink)->left_);
        node.document_ = std::move((*successorLink)->document_);
        *successorLink = std::move((*successorLink)->right_);
    }

    --size_;

    return true;
}

std::size_t BST::size() const { return size_; }

std::size_t BST::height() const { return heightOf(root_.get()); }

std::size_t BST::heightOf(const Node *node)
{
    if (node == nullptr)
        return 0;

    const std::size_t left = heightOf(node->left_.get());
    const std::size_t right = heightOf(node->right_.get());
    return 1 + (left > right ? left : right);
}

Selection BST::traverse(const Criterion &criterion) const
{
    Selection result;
    collect(root_.get(), criterion, result);
    return result;
}

void BST::collect(const Node *node, const Criterion &criterion, Selection &result)
{
    if (node == nullptr)
        return;

    collect(node->left_.get(), criterion, result);
    if (criterion.matches(*node->document_))
        result.pushBack(node->document_);
    collect(node->right_.get(), criterion, result);
}
