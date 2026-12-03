#include "AI.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <random>

SearchInput SearchFrom(const Game& game, int difficulty) {
    SearchInput input;
    input.state = game.state();
    input.history = game.positions();  /// Chỉ lấy các thế trên nhánh đang chơi.
    input.komi2 = game.komi2();
    input.difficulty = difficulty;
    input.canFinish = game.passCount() == 1 && game.checkScore().canDeclareWinner;
    return input;
}

namespace {
using Clock = std::chrono::steady_clock;
constexpr int Infinity = 1000000;
constexpr int Width = 14;
constexpr int DefaultBudgetMs[] = {50, 500, 500};  /// Easy, Medium, Hard

/// Cả cây tìm kiếm dùng chung một hạn chót, kể cả các lần tăng độ sâu.
struct Budget {
    Clock::time_point deadline;
    std::shared_ptr<std::atomic_bool> cancel;
    bool timedOut = false;

    bool cancelled() const { return cancel && cancel->load(); }

    bool stop() {
        if (cancelled() || timedOut) return true;
        timedOut = Clock::now() >= deadline;
        return timedOut;
    }
};

struct Candidate {
    Point point;
    int priority;
};

/// Chấm mỗi chuỗi đúng một lần. Khi cần sinh nước, ghi luôn các khí chiến thuật.
int evaluate(const Board& board, int turn, Budget& budget, int (*priority)[19] = nullptr) {
    bool visited[19][19]{};
    int score = 0;
    for (int r = 0; r < board.size; ++r) {
        if (budget.stop()) return 0;
        for (int c = 0; c < board.size; ++c) {
            int color = board.at(r, c);
            if (color == EMPTY || visited[r][c]) continue;
            Group group = findGroup(board, r, c);
            for (Point stone : group.stones) visited[stone.row][stone.col] = true;

            int stones = static_cast<int>(group.stones.size());
            int liberties = static_cast<int>(group.liberties.size());
            int value = 10 * stones + std::min(liberties, 4);
            if (liberties == 1) {
                value -= 7 * stones;
                Point last = group.liberties.front();
                if (priority) priority[last.row][last.col] += 50 * stones;
            }
            score += color == turn ? value : -value;
        }
    }
    return score;
}

std::vector<Candidate> candidates(const Board& board, int turn, Budget& budget) {
    int priority[19][19]{};
    evaluate(board, turn, budget, priority);
    std::vector<Candidate> moves;
    for (int r = 0; r < board.size; ++r) {
        if (budget.stop()) return {};
        for (int c = 0; c < board.size; ++c) {
            if (board.at(r, c) != EMPTY) continue;
            /// Khi chưa phải bắt/cứu quân, ưu tiên đường ba và đường bốn.
            int edge = std::min({r, c, board.size - 1 - r, board.size - 1 - c});
            int rank = priority[r][c] - std::abs(edge - 2);
            if (isStarPoint(board.size, r, c)) rank += 3;
            moves.push_back({{r, c}, rank});
        }
    }
    std::stable_sort(moves.begin(), moves.end(), [](const Candidate& a, const Candidate& b) {
        return a.priority > b.priority;
    });
    return moves;
}

struct Search {
    std::vector<Board> history;
    Budget& budget;
    bool prune;

    /// điểm tốt nhất của mình = max(-điểm tốt nhất của đối thủ).
    int minimax(const Board& board, int turn, int depth, int alpha, int beta,
                Event* choice = nullptr) {
        if (budget.stop()) return 0;
        if (depth == 0) return evaluate(board, turn, budget);

        int best = -Infinity;
        int legal = 0;
        int opponent = turn == BLACK ? WHITE : BLACK;
        for (const Candidate& candidate : candidates(board, turn, budget)) {
            if (budget.stop()) return 0;
            Point p = candidate.point;
            MoveResult trial = tryMove(board, turn, p.row, p.col, history);
            if (!trial.ok) continue;
            history.push_back(trial.after);
            int score = -minimax(trial.after, opponent, depth - 1, -beta, -alpha);
            history.pop_back();  /// Superko chỉ dùng lịch sử của nhánh hiện tại.
            if (budget.stop()) return 0;
            if (score > best) {
                best = score;
                if (choice) *choice = {Action::Place, p.row, p.col, turn, trial.captured};
            }
            if (prune) {
                alpha = std::max(alpha, best);
                if (alpha >= beta) break;
            }
            if (++legal == Width) break;
        }
        /// Bản mẫu dừng đánh giá nhánh giả lập khi hết nước đặt hợp lệ.
        return best == -Infinity ? evaluate(board, turn, budget) : best;
    }
};
AIResult chooseMove(const SearchInput& input, int difficulty, unsigned seed, Budget& budget) {
    AIResult result;
    if (input.state.phase != Phase::Playing) return result;
    const Board& board = input.state.board;
    int turn = input.state.turn;
    result.hasMove = true;
    result.move = {Action::Pass, -1, -1, turn, 0};
    if (budget.stop() || (input.canFinish && input.state.passCount == 1)) return result;

    /// Easy lấy nước hợp lệ ngẫu nhiên đầu tiên. Hai mức kia giữ nó làm dự phòng.
    std::vector<Point> empty;
    for (int r = 0; r < board.size; ++r)
        for (int c = 0; c < board.size; ++c)
            if (board.at(r, c) == EMPTY) empty.push_back({r, c});
    std::mt19937 rng(seed);
    std::shuffle(empty.begin(), empty.end(), rng);
    for (Point p : empty) {
        if (budget.stop()) break;
        MoveResult trial = tryMove(board, turn, p.row, p.col, input.history);
        if (trial.ok) {
            result.move = {Action::Place, p.row, p.col, turn, trial.captured};
            break;
        }
    }

    if (budget.stop() || difficulty == 0 || result.move.action == Action::Pass) return result;

    const bool hard = difficulty == 2;
    const int maxDepth = hard ? 4 : 2;
    Search search{{}, budget, hard};
    search.history.reserve(input.history.size() + maxDepth);
    for (const Board& previous : input.history) {
        if (budget.stop()) return result;
        search.history.push_back(previous);
    }
    for (int depth = 1; depth <= maxDepth; ++depth) {
        Event best = result.move;
        search.minimax(board, turn, depth, -Infinity, Infinity, &best);
        if (budget.stop()) break;  /// Bỏ kết quả của vòng chưa hoàn tất.
        result.move = best;
        result.completedDepth = depth;
    }
    return result;
}
} /// namespace

AIResult Think(const SearchInput& input, int budgetMs, unsigned seed,
               std::shared_ptr<std::atomic_bool> cancel) {
    const auto start = Clock::now();
    const int difficulty = std::clamp(input.difficulty, 0, 2);
    const int limitMs = budgetMs > 0 ? budgetMs : DefaultBudgetMs[difficulty];
    Budget budget{start + std::chrono::milliseconds(limitMs), cancel};

    AIResult result = chooseMove(input, difficulty, seed, budget);
    if (budget.cancelled()) {
        result = {};
        result.cancelled = true;
    } else {
        result.timedOut = budget.timedOut;
    }
    result.elapsedMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    return result;
}
