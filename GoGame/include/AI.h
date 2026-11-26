#ifndef GO_TEAM_AI_H
#define GO_TEAM_AI_H

#include "Game.h"
#include <atomic>
#include <memory>
// Help me naknak
struct SearchInput {
    State state;
    std::vector<Board> history;
    int komi2 = 13, difficulty = 0;
};

struct AIResult {
    Event move;
    bool hasMove = false, cancelled = false;
};

SearchInput SearchFrom(const Game& game, int difficulty);
AIResult Think(const SearchInput& input, int budgetMs = 0, unsigned seed = 160,
               std::shared_ptr<std::atomic_bool> cancel = nullptr);

#endif
