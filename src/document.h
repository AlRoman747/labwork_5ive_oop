#pragma once

#include <string>

class Document
{
private:
    std::string title_;
    std::string author_;
    std::size_t size_;
    static std::size_t aliveCount_;

public:
    Document(const std::string &title, const std::string &author, std::size_t size);
    Document(const Document &other);
    Document(Document &&other) noexcept;
    ~Document();
    Document &operator=(const Document &other) = default;
    Document &operator=(Document &&other) noexcept = default;
    bool operator<(const Document &other) const;
    bool operator==(const Document &other) const;
    const std::string &getTitle() const;
    const std::string &getAuthor() const;
    std::size_t getSize() const;
    static std::size_t getAliveCount();
};