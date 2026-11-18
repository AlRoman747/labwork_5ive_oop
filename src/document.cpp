#include <document.h>

std::size_t Document::aliveCount_ = 0;

Document::Document(const std::string &title, const std::string &author, std::size_t size) : title_(title), author_(author), size_(size) { ++aliveCount_; }

Document::Document(const Document &other) : title_(other.title_), author_(other.author_), size_(other.size_) { ++aliveCount_; }

Document::Document(Document &&other) noexcept : title_(std::move(other.title_)), author_(std::move(other.author_)), size_(other.size_) { ++aliveCount_; }

Document::~Document() { --aliveCount_; }

bool Document::operator<(const Document &other) const { return size_ < other.size_; }

bool Document::operator==(const Document &other) const { return size_ == other.size_; }

const std::string &Document::getTitle() const { return title_; }

const std::string &Document::getAuthor() const { return author_; }

std::size_t Document::getSize() const { return size_; }

std::size_t Document::getAliveCount() { return aliveCount_; }