#pragma once

#include "Game.h"
#include <atomic>
#include <memory>

/// Bản chụp của ván tại thời điểm đến lượt máy.
struct SearchInput {
    State state;
    std::vector<Board> history;
    int komi2 = 13;
    int difficulty = 0;  /// 0: Easy, 1: Medium, 2: Hard
    bool canFinish = false;
};

struct AIResult {
    Event move;
    bool hasMove = false;
    bool cancelled = false;
    int completedDepth = 0;  /// Số lượt đơn đã xét xong.
    bool timedOut = false;   /// Hết budget vẫn trả nước dự phòng hoặc nước ở độ sâu đã xong.
    double elapsedMs = 0;    /// Thời gian thực tế bên trong Think().
};

SearchInput SearchFrom(const Game& game, int difficulty);
/// budgetMs áp dụng cho cả lượt tìm. Giá trị <= 0 dùng mặc định theo mức.
AIResult Think(const SearchInput& input, int budgetMs = 0, unsigned seed = 160,
               std::shared_ptr<std::atomic_bool> cancel = nullptr);
