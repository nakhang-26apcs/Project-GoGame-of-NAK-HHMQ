#include "Game.h"

#include <algorithm>
#include <queue>
#include <set>
#include <stdexcept>
#include <utility>

namespace {
/// Trả về màu quân đối phương (Đen <-> Trắng).
int otherColor(int color) { return color == BLACK ? WHITE : BLACK; }

/// Đặt sẵn H quân Đen chấp lên các điểm sao (Hoshi) theo công thức Phụ lục mục 16 trong Idea.backup.
void setupHandicap(Board& board, int handicap) {
    if (handicap < 2) return;
    const int n = board.size;
    const int d = n == 9 ? 2 : 3;
    const int far = n - 1 - d;
    const int mid = (n - 1) / 2;
    const Point point[9] = {
        {d, far}, {far, d}, {far, far}, {d, d},
        {mid, far}, {mid, d}, {d, mid}, {far, mid}, {mid, mid}
    };

    /// Với H = 5, 7, 9 thì có đặt quân ở tâm C = (mid, mid); với H = 6, 8 thì bỏ qua tâm.
    int outerCount = handicap;
    if (handicap == 5) outerCount = 4;
    if (handicap == 7) outerCount = 6;
    if (handicap == 9) outerCount = 8;
    for (int i = 0; i < outerCount; i++) {
        board.set(point[i].row, point[i].col, BLACK);
    }
    if (handicap == 5 || handicap == 7 || handicap == 9) {
        board.set(point[8].row, point[8].col, BLACK);
    }
}

/// Kiểm tra sự kiện có phải là một nước đi (Đặt quân hoặc Bỏ lượt) hay không.
bool isMoveAction(Action action) {
    return action == Action::Place || action == Action::Pass;
}
} /// namespace

/// Kiểm tra và mô phỏng nước đặt quân trên bản sao của bàn cờ.
MoveResult tryMove(const Board& board, int turn, int row, int col,
                   const std::vector<Board>& history) {
    if (turn != BLACK && turn != WHITE) return {false, Error::NotPlaying, board, 0};
    if (!board.inside(row, col)) return {false, Error::Outside, board, 0};
    if (board.at(row, col) != EMPTY) return {false, Error::Occupied, board, 0};

    Board trial = board; /// Thực hiện mọi bước thử trên bản sao để không làm hỏng bàn cờ thật.
    trial.set(row, col, turn);
    const int enemy = otherColor(turn);
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    bool processed[19][19]{};
    int capturedNow = 0;

    /// Bước 1: Xét bắt các chuỗi quân đối phương kề bên bị hết khí TRƯỚC khi xét tự sát.
    for (int k = 0; k < 4; k++) {
        int rr = row + dr[k], cc = col + dc[k];
        if (!trial.inside(rr, cc) || trial.at(rr, cc) != enemy || processed[rr][cc]) continue;
        Group group = findGroup(trial, rr, cc);
        for (Point p : group.stones) processed[p.row][p.col] = true;
        if (group.liberties.empty()) {
            for (Point p : group.stones) {
                trial.set(p.row, p.col, EMPTY);
                capturedNow++;
            }
        }
    }

    /// Bước 2: Kiểm tra luật tự sát (chuỗi quân của mình sau khi đặt không còn khí nào).
    if (findGroup(trial, row, col).liberties.empty()) {
        return {false, Error::Suicide, board, 0};
    }

    /// Bước 3: Kiểm tra Positional Superko (cấm lặp lại bất kỳ thế cờ nào đã xuất hiện).
    for (const Board& oldBoard : history) {
        if (trial.sameAs(oldBoard)) return {false, Error::Superko, board, 0};
    }

    return {true, Error::None, trial, capturedNow};
}

/// Tính điểm diện tích theo luật Trung Quốc (Area Scoring) bằng thuật toán loang BFS.
Score countArea(const Board& board, int komi2) {
    Score s;
    s.komi2 = komi2;
    bool seen[19][19]{};
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    for (int r = 0; r < board.size; ++r) {
        for (int c = 0; c < board.size; ++c) {
            int cell = board.at(r, c);
            if (cell == BLACK) {
                ++s.blackStones;
                continue;
            }
            if (cell == WHITE) {
                ++s.whiteStones;
                continue;
            }
            if (seen[r][c]) continue;

            /// Dùng BFS loang toàn bộ vùng giao điểm trống liên thông.
            std::queue<Point> q;
            q.push({r, c});
            seen[r][c] = true;
            int regionSize = 0;
            int touchedColors = 0; /// Bitmask: bit 1 là chạm Đen, bit 2 là chạm Trắng.

            while (!q.empty()) {
                Point p = q.front();
                q.pop();
                ++regionSize;

                for (int d = 0; d < 4; ++d) {
                    int nr = p.row + dr[d];
                    int nc = p.col + dc[d];
                    if (!board.inside(nr, nc)) continue;

                    int neighborColor = board.at(nr, nc);
                    if (neighborColor != EMPTY) {
                        touchedColors |= (1 << neighborColor);
                    } else if (!seen[nr][nc]) {
                        seen[nr][nc] = true;
                        q.push({nr, nc});
                    }
                }
            }

            /// Vùng trống chỉ tiếp giáp duy nhất quân Đen -> Đất của Đen.
            if (touchedColors == (1 << BLACK)) {
                s.blackTerritory += regionSize;
            }
            /// Vùng trống chỉ tiếp giáp duy nhất quân Trắng -> Đất của Trắng.
            else if (touchedColors == (1 << WHITE)) {
                s.whiteTerritory += regionSize;
            }
            /// Vùng trống tiếp giáp cả 2 màu hoặc không chạm màu nào -> Vùng trung lập / chưa xác định.
            else {
                s.neutral += regionSize;
                ++s.undeterminedRegions;
                if (s.neutralSample.size() < 6) {
                    s.neutralSample.push_back({r, c});
                }
            }
        }
    }
    return s;
}

/// Phân tích các chuỗi quân trên bàn đã sống bất tử (đủ 2 mắt kín) hay chưa xác định (Benson).
Analysis analyzePosition(const Board& board) {
    Analysis out;
    int ids[19][19];
    for (auto& row : ids) std::fill(row, row + 19, -1);

    /// Gom tất cả các chuỗi quân hiện có trên bàn cờ.
    std::vector<Group> groups;
    std::vector<int> colors;
    for (int r = 0; r < board.size; ++r) {
        for (int c = 0; c < board.size; ++c) {
            if (board.at(r, c) != EMPTY && ids[r][c] < 0) {
                int id = static_cast<int>(groups.size());
                Group g = findGroup(board, r, c);
                for (Point p : g.stones) ids[p.row][p.col] = id;
                groups.push_back(g);
                colors.push_back(board.at(r, c));
            }
        }
    }

    /// Gom các vùng trống và tìm các chuỗi quân bao quanh từng vùng trống.
    struct Region {
        std::vector<Point> points;
        std::set<int> boundary;
        int color = EMPTY;
    };
    std::vector<Region> regions;
    bool seen[19][19]{};
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    for (int r = 0; r < board.size; ++r) {
        for (int c = 0; c < board.size; ++c) {
            if (board.at(r, c) == EMPTY && !seen[r][c]) {
                Region z;
                std::queue<Point> q;
                q.push({r, c});
                seen[r][c] = true;
                int mask = 0;
                while (!q.empty()) {
                    Point p = q.front();
                    q.pop();
                    z.points.push_back(p);
                    for (int d = 0; d < 4; ++d) {
                        int nr = p.row + dr[d];
                        int nc = p.col + dc[d];
                        if (!board.inside(nr, nc)) continue;
                        if (board.at(nr, nc) != EMPTY) {
                            z.boundary.insert(ids[nr][nc]);
                            mask |= (1 << board.at(nr, nc));
                        } else if (!seen[nr][nc]) {
                            seen[nr][nc] = true;
                            q.push({nr, nc});
                        }
                    }
                }
                z.color = (mask == (1 << BLACK))   ? BLACK
                          : (mask == (1 << WHITE)) ? WHITE
                                                   : EMPTY;
                regions.push_back(z);
            }
        }
    }

    /// Lặp loại bỏ các chuỗi quân không có đủ tối thiểu 2 vùng mắt kín độc lập (vital regions).
    std::vector<bool> alive(groups.size(), true);
    std::vector<bool> usable(regions.size(), true);
    bool changed = true;
    while (changed) {
        changed = false;
        for (std::size_t i = 0; i < regions.size(); ++i) {
            if (regions[i].color == EMPTY) usable[i] = false;
            for (int id : regions[i].boundary) {
                if (!alive[id]) usable[i] = false;
            }
        }
        std::vector<int> removeList;
        for (std::size_t id = 0; id < groups.size(); ++id) {
            if (!alive[id]) continue;
            int vitalRegions = 0;
            for (std::size_t i = 0; i < regions.size(); ++i) {
                if (usable[i] && regions[i].color == colors[id] &&
                    regions[i].boundary.count(static_cast<int>(id))) {
                    bool allLiberties = true;
                    for (Point p : regions[i].points) {
                        bool touchesGroup = false;
                        for (int d = 0; d < 4; ++d) {
                            int nr = p.row + dr[d];
                            int nc = p.col + dc[d];
                            if (board.inside(nr, nc) && ids[nr][nc] == static_cast<int>(id)) {
                                touchesGroup = true;
                            }
                        }
                        if (!touchesGroup) {
                            allLiberties = false;
                            break;
                        }
                    }
                    if (allLiberties) ++vitalRegions;
                }
            }
            if (vitalRegions < 2) removeList.push_back(static_cast<int>(id));
        }
        for (int id : removeList) {
            alive[id] = false;
            changed = true;
        }
    }

    /// Ghi nhận số nhóm đã sống chắc chắn và số nhóm chưa xác định.
    for (std::size_t id = 0; id < groups.size(); ++id) {
        if (alive[id]) {
            ++out.aliveGroups;
        } else {
            ++out.unresolvedGroups;
            if (!groups[id].stones.empty() && out.unresolvedSample.size() < 6) {
                out.unresolvedSample.push_back(groups[id].stones.front());
            }
        }
        for (Point p : groups[id].stones) {
            out.labels[p.row][p.col] = alive[id] ? 1 : 2;
        }
    }
    return out;
}

Game::Game(int size, int handicap) { newGame(size, handicap); }

/// Khởi tạo ván đấu mới theo kích thước bàn và mức chấp H.
void Game::newGame(int size, int handicap) {
    if (size != 9 && size != 13 && size != 19) {
        throw std::invalid_argument("Invalid board size");
    }
    const int maxHandicap = size == 9 ? 5 : 9;
    if (handicap < 0 || handicap > maxHandicap) {
        throw std::invalid_argument("Invalid handicap level");
    }

    size_ = size;
    handicap_ = handicap;
    /// Quy tắc điểm bù Komi theo Idea.backup:
    /// H = 0 -> Trắng nhận 6.5 điểm (komi2 = 13)
    /// H = 1 -> Trắng nhận 0.5 điểm (komi2 = 1)
    /// H >= 2 -> Trắng nhận H - 0.5 điểm (komi2 = 2 * H - 1)
    komi2_ = (handicap == 0) ? 13 : (handicap == 1 ? 1 : 2 * handicap - 1);
    compensation2_ = (handicap >= 2) ? (2 * handicap - 1) : 0;

    State initial;
    initial.board = Board(size);
    setupHandicap(initial.board, handicap);
    /// Nếu chấp từ 2 quân trở lên thì Trắng đi trước, ngược lại Đen đi trước.
    initial.turn = (handicap >= 2) ? WHITE : BLACK;
    initial.finalScore.komi2 = komi2_;

    record_.clear();
    states_.clear();
    states_.push_back(initial);
    cursor_ = 0;
    lastError_ = Error::None;
}

/// Đặt lại ván đấu về trạng thái ban đầu với cùng kích thước bàn và mức chấp.
void Game::reset() {
    newGame(size_, handicap_);
}

/// Lấy danh sách các thế cờ trên nhánh lịch sử hiện hành để kiểm tra Positional Superko.
std::vector<Board> Game::positions() const {
    std::vector<Board> result;
    result.push_back(states_[0].board);
    for (int i = 0; i < cursor_; ++i) {
        if (record_[i].action == Action::Place) {
            result.push_back(states_[i + 1].board);
        }
    }
    return result;
}

/// Lưu sự kiện và trạng thái mới vào timeline; tự động cắt bỏ nhánh Redo cũ nếu người chơi vừa Undo.
void Game::commit(const Event& event, const State& nextState) {
    record_.resize(cursor_);
    states_.resize(cursor_ + 1);
    record_.push_back(event);
    states_.push_back(nextState);
    ++cursor_;
}

/// Thực hiện nước đặt quân tại (row, col).
bool Game::play(int row, int col) {
    lastError_ = Error::None;
    if (phase() != Phase::Playing) {
        lastError_ = Error::NotPlaying;
        return false;
    }

    MoveResult move = tryMove(board(), turn(), row, col, positions());
    lastError_ = move.error;
    if (!move.ok) return false;

    State next = state();
    int mover = next.turn;
    next.board = move.after;
    if (mover == BLACK) next.capturedBlack += move.captured;
    else next.capturedWhite += move.captured;
    next.lastCaptured = move.captured;
    next.lastRow = row;
    next.lastCol = col;
    next.moveCount++;
    next.passCount = 0; /// Một nước đặt hợp lệ đưa số lần Pass liên tiếp về 0.
    next.turn = otherColor(mover);

    commit({Action::Place, row, col, mover, move.captured}, next);
    return true;
}

/// Thực hiện bỏ lượt (Pass); đủ 2 lần Pass liên tiếp sẽ chuyển sang giai đoạn kiểm tra điểm.
bool Game::pass() {
    if (phase() != Phase::Playing) return false;
    State next = state();
    int mover = next.turn;
    next.passCount++;
    next.moveCount++;
    next.lastCaptured = 0;
    next.turn = otherColor(mover);
    if (next.passCount == 2) {
        next.phase = Phase::ScoringReview;
    }

    commit({Action::Pass, -1, -1, mover, 0}, next);
    return true;
}

/// Tiếp tục ván đấu khi chưa thể chốt điểm: giữ nguyên bàn cờ và lượt đi, đưa số Pass về 0.
bool Game::resume() {
    if (phase() != Phase::ScoringReview) return false;
    State next = state();
    next.phase = Phase::Playing;
    next.passCount = 0;
    commit({Action::Resume, -1, -1, EMPTY, 0}, next);
    return true;
}

/// Xử lý đầu hàng: bên còn lại thắng ngay lập tức mà không cần tính điểm cuối ván.
bool Game::resign(int color) {
    if (phase() == Phase::Finished || (color != BLACK && color != WHITE)) return false;
    State next = state();
    next.winnerByResign = otherColor(color);
    next.phase = Phase::Finished;
    commit({Action::Resign, -1, -1, color, 0}, next);
    return true;
}

/// Chỉ chốt ván sau hai lượt bỏ và khi đã xác định được bên thắng.
bool Game::completeScore() {
    if (phase() != Phase::ScoringReview) return false;
    const ScoreCheck check = checkScore();
    if (!check.canDeclareWinner) return false;

    commitScore(check.score);
    return true;
}

void Game::commitScore(const Score& score) {
    State next = state();
    next.finalScore = score;
    next.phase = Phase::Finished;
    commit({Action::ScoreCompleted, -1, -1, EMPTY, 0}, next);
}

/// Kiểm tra xem có thể hoàn tác (Undo) nước đi trước đó hay không.
bool Game::canUndo() const {
    if (phase() == Phase::Finished) return false;
    for (int i = cursor_ - 1; i >= 0; --i) {
        if (isMoveAction(record_[i].action)) return true;
    }
    return false;
}

/// Kiểm tra xem có thể làm lại (Redo) nước đi vừa hoàn tác hay không.
bool Game::canRedo() const {
    if (phase() == Phase::Finished) return false;
    for (int i = cursor_; i < end(); ++i) {
        if (isMoveAction(record_[i].action)) return true;
    }
    return false;
}

/// Hoàn tác 1 nước đi (Place hoặc Pass) trong chế độ PvP.
bool Game::undo() {
    if (!canUndo()) return false;
    for (int i = cursor_ - 1; i >= 0; --i) {
        if (isMoveAction(record_[i].action)) {
            cursor_ = i;
            lastError_ = Error::None;
            return true;
        }
    }
    return false;
}

/// Làm lại 1 nước đi đã Undo trước đó.
bool Game::redo() {
    if (!canRedo()) return false;
    int target = cursor_;
    while (target < end() && !isMoveAction(record_[target].action)) {
        ++target;
    }
    if (target == end()) return false;
    ++target;
    while (target < end() && !isMoveAction(record_[target].action)) {
        ++target;
    }
    cursor_ = target;
    lastError_ = Error::None;
    return true;
}

/// Tính điểm diện tích trên bàn thật và kiểm tra xem có thể kết luận người thắng hay chưa.
ScoreCheck Game::checkScore() const {
    ScoreCheck result;
    result.score = countArea(board(), komi2_);
    result.analysis = analyzePosition(board());
    result.boardEmpty = board().isEmpty();
    result.hasUnresolvedGroups = (result.analysis.unresolvedGroups > 0);
    result.currentLeader = result.score.winner();

    const int leader = result.currentLeader;
    if (result.boardEmpty || leader == EMPTY) return result;

    // Chỉ trên bản sao, giả sử các nhóm chưa rõ của bên dẫn đều chết và đối thủ giữ hết quân.
    Board worstBoard = board();
    for (int r = 0; r < worstBoard.size; ++r) {
        for (int c = 0; c < worstBoard.size; ++c) {
            if (worstBoard.at(r, c) == leader && result.analysis.labels[r][c] == 2) {
                worstBoard.set(r, c, EMPTY);
            }
        }
    }

    // Bỏ quân có thể làm đất đổi chủ. Tính lại rồi cho đối thủ cả phần trung lập còn lại.
    const Score worst = countArea(worstBoard, komi2_);
    const int leader2 = leader == BLACK ? worst.black2() : worst.white2();
    const int trailing2 = leader == BLACK ? worst.white2() : worst.black2();
    result.canDeclareWinner = leader2 > trailing2 + 2 * worst.neutral;
    return result;
}

/// Dựng lại bản lưu qua các thao tác của Game, rồi khôi phục mốc Undo/Redo.
bool Game::restoreRecord(const std::vector<Event>& record, int cursor) {
    if (cursor < 0 || cursor > static_cast<int>(record.size()) || record.size() > 4000)
        return false;

    Game restored(size_, handicap_);
    for (const Event& event : record) {
        bool ok = false;
        switch (event.action) {
        case Action::Place: ok = restored.play(event.row, event.col); break;
        case Action::Pass: ok = restored.pass(); break;
        case Action::Resume: ok = restored.resume(); break;
        case Action::Resign: ok = restored.resign(event.color); break;
        case Action::ScoreCompleted:
            // Phát lại kết quả đã lưu, kể cả ván cũ từng cho phép chốt khi đang chơi.
            if (restored.phase() == Phase::Finished) return false;
            restored.commitScore(countArea(restored.board(), restored.komi2()));
            ok = true;
            break;
        }
        if (!ok) return false;
        const Event& actual = restored.record().back();
        if (actual.action != event.action || actual.row != event.row || actual.col != event.col ||
            actual.color != event.color || actual.captured != event.captured)
            return false;
    }
    if (restored.phase() == Phase::Finished && cursor != restored.end()) return false;
    restored.cursor_ = cursor;
    *this = std::move(restored);
    return true;
}
