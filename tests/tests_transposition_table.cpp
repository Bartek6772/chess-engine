#include "transposition_table.hpp"
#include <gtest/gtest.h>

namespace {
constexpr uint64_t HASH = 0x123456789ABCDEF0;
const Move MOVE = Move({ 4, 1 }, { 4, 3 }, MoveType::DoublePush);
} // namespace

TEST(TranspositionTable, ReturnsStoredEntry) {
    TranspositionTable table(1);
    table.store({ HASH, -123, 7, LOWER_BOUND, MOVE });

    const TTEntry* entry = table.get(HASH);
    ASSERT_NE(entry, nullptr);
    EXPECT_EQ(entry->score, -123);
    EXPECT_EQ(entry->depth, 7);
    EXPECT_EQ(entry->flag, LOWER_BOUND);
    EXPECT_EQ(entry->best_move, MOVE);
}

TEST(TranspositionTable, DoesNotReturnOtherPosition) {
    TranspositionTable table(1);
    table.store({ HASH, 10, 1, EXACT, MOVE });

    // Differs only in the lowest bit, so it uses the same index
    EXPECT_EQ(table.get(HASH ^ 1), nullptr);
}

TEST(TranspositionTable, ClearRemovesEntries) {
    TranspositionTable table(1);
    table.store({ HASH, 10, 1, EXACT, MOVE });
    table.clear();

    EXPECT_EQ(table.get(HASH), nullptr);
}
