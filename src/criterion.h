#pragma once
#include "document.h"
#include <cstddef>
#include <string>

class Criterion
{
public:
    virtual ~Criterion() = default;
    virtual bool matches(const Document &document) const = 0;
};

class DocumentCriterion : public Criterion
{
private:
    std::size_t lo_;
    std::size_t hi_;
    std::string author_;

public:
    DocumentCriterion(std::size_t lo, std::size_t hi, const std::string &author);
    bool matches(const Document &document) const override;
};

class NonEmptySizeCriterion : public Criterion
{
public:
    bool matches(const Document &document) const override;
};