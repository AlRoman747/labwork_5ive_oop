#include "bst.h"
#include "criterion.h"
#include "selection.h"

#include <gtest/gtest.h>

#include <initializer_list>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

static_assert(!std::is_copy_constructible_v<BST>);
static_assert(!std::is_copy_assignable_v<BST>);
static_assert(std::is_nothrow_move_constructible_v<BST>);
static_assert(std::is_nothrow_move_assignable_v<BST>);
static_assert(std::has_virtual_destructor_v<Criterion>);
static_assert(std::is_abstract_v<Criterion>);

namespace
{
    class AllDocuments : public Criterion
    {
    public:
        bool matches(const Document &) const override { return true; }
    };

    // Эталон: заполнен только ключ.
    Document key(std::size_t size) { return Document("", "", size); }

    void fill(BST &tree, std::initializer_list<std::size_t> sizes)
    {
        for (std::size_t size : sizes)
            tree.insert(Document("doc" + std::to_string(size), "Ivanov", size));
    }

    std::vector<std::size_t> sizesOf(const Selection &selection)
    {
        std::vector<std::size_t> result;
        for (std::size_t i = 0; i < selection.size(); ++i)
            if (const auto document = selection[i].lock())
                result.push_back(document->getSize());
        return result;
    }

    std::vector<std::size_t> keys(const BST &tree) { return sizesOf(tree.traverse(AllDocuments{})); }

    using Keys = std::vector<std::size_t>;
}

TEST(Document, ComparesOnlyKey)
{
    const Document a("A", "X", 10), b("B", "Y", 10), c("A", "X", 20);
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a < b);
    EXPECT_FALSE(b < a);
    EXPECT_TRUE(a < c);
    EXPECT_FALSE(a == c);
}

TEST(BSTInsert, IncreasesSizeAndRejectsDuplicate)
{
    BST tree;
    EXPECT_TRUE(tree.insert(Document("first", "Ivanov", 10)));
    EXPECT_EQ(tree.size(), 1u);
    EXPECT_FALSE(tree.insert(Document("second", "Petrov", 10)));
    EXPECT_EQ(tree.size(), 1u);

    const auto found = tree.find(key(10)).lock();
    ASSERT_TRUE(found);
    EXPECT_EQ(found->getTitle(), "first");
}

TEST(BSTFind, ReturnsStoredRecordNotReference)
{
    BST tree;
    tree.insert(Document("Report", "Ivanov", 10));

    const auto found = tree.find(key(10)).lock();
    ASSERT_TRUE(found);
    EXPECT_EQ(found->getTitle(), "Report");
    EXPECT_EQ(found->getAuthor(), "Ivanov");
}

TEST(BSTFind, MissingAndRemovedKeysGiveEmptyPointer)
{
    BST tree;
    EXPECT_TRUE(tree.find(key(1)).expired());
    fill(tree, {10, 5});
    EXPECT_TRUE(tree.find(key(7)).expired());

    const auto observer = tree.find(key(5));
    EXPECT_EQ(observer.use_count(), 1);
    EXPECT_TRUE(tree.remove(key(5)));
    EXPECT_TRUE(observer.expired());
    EXPECT_TRUE(tree.find(key(5)).expired());
}

TEST(BSTHeight, EmptyLeafAndSeveralLevels)
{
    BST tree;
    EXPECT_EQ(tree.height(), 0u);
    fill(tree, {50});
    EXPECT_EQ(tree.height(), 1u);
    fill(tree, {30, 70});
    EXPECT_EQ(tree.height(), 2u);
    fill(tree, {20, 10});
    EXPECT_EQ(tree.height(), 4u);
}

TEST(BSTTraverse, ForwardAscendingBackwardDescending)
{
    BST tree;
    fill(tree, {50, 30, 70, 20, 40, 60, 80});

    const Selection all = tree.traverse(AllDocuments{});
    EXPECT_EQ(sizesOf(all), (Keys{20, 30, 40, 50, 60, 70, 80}));

    Keys backward;
    for (std::size_t i = all.size(); i > 0; --i)
    {
        const auto document = all[i - 1].lock();
        ASSERT_TRUE(document);
        backward.push_back(document->getSize());
    }
    EXPECT_EQ(backward, (Keys{80, 70, 60, 50, 40, 30, 20}));
}

TEST(BSTRemove, Leaf)
{
    BST tree;
    fill(tree, {50, 30, 70});
    EXPECT_TRUE(tree.remove(key(30)));
    EXPECT_EQ(tree.size(), 2u);
    EXPECT_EQ(keys(tree), (Keys{50, 70}));
}

TEST(BSTRemove, NodeWithOneChild)
{
    BST tree;
    fill(tree, {50, 30, 70, 20, 80});
    EXPECT_TRUE(tree.remove(key(30))); // только левый ребёнок
    EXPECT_EQ(keys(tree), (Keys{20, 50, 70, 80}));
    EXPECT_TRUE(tree.remove(key(70))); // только правый ребёнок
    EXPECT_EQ(keys(tree), (Keys{20, 50, 80}));
    EXPECT_EQ(tree.size(), 3u);
    EXPECT_EQ(tree.height(), 2u);
}

TEST(BSTRemove, RootWithTwoChildrenAndDeepSuccessor)
{
    BST tree;
    fill(tree, {50, 30, 80, 60, 90, 70});
    const auto successor = tree.find(key(60));

    EXPECT_TRUE(tree.remove(key(50))); // преемник 60, у него есть правый ребёнок
    EXPECT_EQ(tree.size(), 5u);
    EXPECT_EQ(keys(tree), (Keys{30, 60, 70, 80, 90}));
    EXPECT_FALSE(successor.expired()); // запись преемника переехала, а не копировалась
    EXPECT_FALSE(tree.find(key(70)).expired());
}

TEST(BSTRemove, TwoChildrenSuccessorIsRightChild)
{
    BST tree;
    fill(tree, {50, 30, 70, 80});
    EXPECT_TRUE(tree.remove(key(50)));
    EXPECT_EQ(keys(tree), (Keys{30, 70, 80}));
    EXPECT_EQ(tree.size(), 3u);
}

TEST(BSTRemove, MissingKeyAndEmptyTree)
{
    BST tree;
    EXPECT_FALSE(tree.remove(key(1)));
    fill(tree, {10, 5, 15});
    EXPECT_FALSE(tree.remove(key(7)));
    EXPECT_EQ(tree.size(), 3u);
    EXPECT_EQ(keys(tree), (Keys{5, 10, 15}));
}

TEST(BSTMove, ConstructorAndAssignmentEmptyTheSource)
{
    const std::size_t before = Document::getAliveCount();
    {
        BST source;
        fill(source, {10, 5, 15});

        BST moved(std::move(source));
        EXPECT_EQ(moved.size(), 3u);
        EXPECT_EQ(source.size(), 0u);
        EXPECT_EQ(source.height(), 0u);

        BST target;
        fill(target, {100});
        target = std::move(moved);
        EXPECT_EQ(keys(target), (Keys{5, 10, 15}));
        EXPECT_EQ(moved.size(), 0u);
        EXPECT_EQ(Document::getAliveCount(), before + 3); // запись 100 освобождена
    }
    EXPECT_EQ(Document::getAliveCount(), before);
}

TEST(Criterion, VariantSelectsByRangeAndAuthorInKeyOrder)
{
    BST tree;
    tree.insert(Document("d", "Ivanov", 200));
    tree.insert(Document("b", "Ivanov", 50));
    tree.insert(Document("c", "Petrov", 100));
    tree.insert(Document("a", "Ivanov", 49));
    tree.insert(Document("e", "Ivanov", 199));

    const Selection selection = tree.traverse(DocumentCriterion(50, 200, "Ivanov"));
    EXPECT_EQ(selection.size(), 2u);
    EXPECT_EQ(sizesOf(selection), (Keys{50, 199})); // lo входит, hi не входит
}

TEST(Criterion, NoMatchesAndEmptyTreeGiveEmptySelection)
{
    BST tree;
    EXPECT_TRUE(tree.traverse(AllDocuments{}).empty());
    fill(tree, {10, 20});

    const Selection selection = tree.traverse(DocumentCriterion(0, 100, "Nobody"));
    EXPECT_TRUE(selection.empty());
    EXPECT_EQ(selection.size(), 0u);
    EXPECT_EQ(selection.capacity(), 0u);
    EXPECT_THROW(selection[0], std::out_of_range);
}

TEST(Criterion, DifferentCriteriaGiveDifferentSelections)
{
    BST tree;
    fill(tree, {0, 10, 20});
    EXPECT_EQ(sizesOf(tree.traverse(NonEmptySizeCriterion{})), (Keys{10, 20}));
    EXPECT_EQ(sizesOf(tree.traverse(DocumentCriterion(0, 15, "Ivanov"))), (Keys{0, 10}));
}

TEST(Criterion, TraverseDoesNotChangeTree)
{
    BST tree;
    fill(tree, {50, 30, 70});
    const Keys before = keys(tree);
    const std::size_t alive = Document::getAliveCount();

    const Selection selection = tree.traverse(NonEmptySizeCriterion{});

    EXPECT_EQ(tree.size(), 3u);
    EXPECT_EQ(tree.height(), 2u);
    EXPECT_EQ(keys(tree), before);
    EXPECT_EQ(Document::getAliveCount(), alive);
    EXPECT_EQ(selection[0].use_count(), 1); // выборка не владеет
}

TEST(Selection, CapacityDoubles)
{
    BST tree;
    fill(tree, {1, 2, 3, 4, 5});
    const Selection selection = tree.traverse(AllDocuments{});
    EXPECT_EQ(selection.size(), 5u);
    EXPECT_EQ(selection.capacity(), 8u);
}

TEST(Selection, CopyIsIndependent)
{
    BST tree;
    fill(tree, {1, 2, 3});
    Selection original = tree.traverse(AllDocuments{});
    const Selection copy(original);
    Selection assigned;
    assigned = original;

    tree.remove(key(2));
    EXPECT_TRUE(original[1].expired());
    EXPECT_TRUE(copy[1].expired());
    EXPECT_TRUE(assigned[1].expired());

    original = Selection{};
    EXPECT_EQ(sizesOf(copy), (Keys{1, 3}));
    EXPECT_EQ(sizesOf(assigned), (Keys{1, 3}));
}

TEST(Selection, MoveLeavesSourceEmpty)
{
    BST tree;
    fill(tree, {1, 2, 3});
    Selection source = tree.traverse(AllDocuments{});

    Selection moved(std::move(source));
    EXPECT_EQ(sizesOf(moved), (Keys{1, 2, 3}));
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.capacity(), 0u);
    EXPECT_THROW(source[0], std::out_of_range);

    Selection target;
    target = std::move(moved);
    EXPECT_EQ(sizesOf(target), (Keys{1, 2, 3}));
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(moved.capacity(), 0u);
}

TEST(Selection, KeepsSizeWhenRecordRemoved)
{
    BST tree;
    fill(tree, {50, 30, 70});
    const Selection selection = tree.traverse(AllDocuments{});

    tree.remove(key(50)); // узел с двумя детьми
    EXPECT_EQ(selection.size(), 3u);
    EXPECT_FALSE(selection[1].lock());
    EXPECT_EQ(sizesOf(selection), (Keys{30, 70}));
}

TEST(Lifetime, AliveCountFollowsTree)
{
    const std::size_t before = Document::getAliveCount();
    Selection selection;
    {
        BST tree;
        fill(tree, {50, 30, 70});
        EXPECT_EQ(Document::getAliveCount(), before + 3);
        tree.remove(key(50));
        EXPECT_EQ(Document::getAliveCount(), before + 2);
        selection = tree.traverse(AllDocuments{});
    }
    EXPECT_EQ(Document::getAliveCount(), before);
    EXPECT_EQ(selection.size(), 2u);
    EXPECT_TRUE(selection[0].expired());
    EXPECT_TRUE(selection[1].expired());
}
