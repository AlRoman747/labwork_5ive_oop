#include <iostream>
#include "criterion.h"

DocumentCriterion::DocumentCriterion(std::size_t lo, std::size_t hi, const std::string &author) : lo_(lo), hi_(hi), author_(author) {}

bool DocumentCriterion::matches(const Document &document) const { return document.getSize() >= lo_ && document.getSize() < hi_ && document.getAuthor() == author_; }

bool NonEmptySizeCriterion::matches(const Document &document) const { return document.getSize() != 0; }