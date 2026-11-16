#ifndef GAME_H
#define GAME_H

#include "Board.h"

#include <string>
#include <vector>

/// Các giai đoạn của ván đấu: Đang chơi, Đang kiểm tra/chốt điểm sau 2 Pass, Đã kết thúc.
enum class Phase { Playing, ScoringReview, Finished };

/// Các mã lỗi khi một nước đặt quân bị từ chối.
enum class Error { None, Outside, Occupied, Suicide, Superko, NotPlaying };

/// Các loại sự kiện được ghi lại trong lịch sử ván cờ (timeline).
enum class Action { Place, Pass, Resume, Resign, ScoreCompleted };

/// Kết quả trả về sau khi kiểm tra thử một nước đặt quân.
struct MoveResult {
    bool ok;
    Error error;
    Board after;    /// Bàn cờ mới sau khi đặt và bắt quân. Nếu nước đi sai thì giữ nguyên bàn cũ.
    int captured;   /// Số quân đối phương bắt được ở nước đi này.
};

/// Cấu trúc lưu kết quả tính điểm diện tích theo luật Trung Quốc (Area Scoring).
struct Score {
    int blackStones = 0;              /// Số quân Đen hiện có trên bàn cờ.
    int whiteStones = 0;              /// Số quân Trắng hiện có trên bàn cờ.
    int blackTerritory = 0;           /// Số giao điểm trống chỉ tiếp giáp duy nhất quân Đen.
    int whiteTerritory = 0;           /// Số giao điểm trống chỉ tiếp giáp duy nhất quân Trắng.
    int neutral = 0;                  /// Tổng số giao điểm trống trung lập / chưa xác định được chủ sở hữu.
    int undeterminedRegions = 0;      /// Số lượng vùng trống chưa xác định thuộc về bên nào.
    std::vector<Point> neutralSample; /// Một số tọa độ đại diện của vùng trống chưa xác định.
    int komi2 = 13;                   /// Điểm bù Komi tính theo đơn vị nửa điểm: 13 = 6.5, 1 = 0.5, 2*H - 1 = H - 0.5.

    /// Nhân đôi điểm số để tính toán bằng số nguyên chính xác tuyệt đối (tránh sai số số thực .5).
    int black2() const { return 2 * (blackStones + blackTerritory); }
    int white2() const { return 2 * (whiteStones + whiteTerritory) + komi2; }
    int winner() const {
        if (black2() > white2()) return BLACK;
        if (white2() > black2()) return WHITE;
        return EMPTY;
    }
};

/// Kết quả phân tích nhóm quân sống bất tử hay chưa xác định (theo thuật toán Benson).
struct Analysis {
    int labels[19][19]{}; /// 0: ô trống, 1: nhóm quân đã chứng minh sống, 2: nhóm quân chưa xác định.
    int aliveGroups = 0;
    int unresolvedGroups = 0;
    std::vector<Point> unresolvedSample; /// Tọa độ đại diện của các nhóm quân chưa rõ sống/chết.

    bool resolved() const { return unresolvedGroups == 0; }
};

/// Kết quả tổng hợp khi người chơi thực hiện thao tác kiểm tra điểm ("check") hoặc khi 2 bên Pass.
struct ScoreCheck {
    Score score;
    Analysis analysis;
    bool boardEmpty = false;
    bool hasUndeterminedRegion = false; /// Còn vùng trống chạm cả 2 màu hoặc chưa phân định ranh giới.
    bool hasUnresolvedGroups = false;   /// Còn nhóm quân chưa chứng minh được sống/chết.
    bool canDeclareWinner = false;      /// Chỉ bằng true khi mọi vùng/nhóm đã rõ và tìm được người thắng.
    int currentLeader = EMPTY;          /// Bên đang dẫn trước tạm thời theo điểm hiện tại.
};

/// Một sự kiện trong lịch sử ván đấu.
struct Event {
    Action action = Action::Pass;
    int row = -1;
    int col = -1;
    int color = EMPTY;
    int captured = 0;
};

/// Ảnh chụp trạng thái đầy đủ của ván cờ tại mỗi mốc lịch sử (phục vụ Undo / Redo / Review).
struct State {
    Board board;
    int turn = BLACK;
    int capturedBlack = 0;
    int capturedWhite = 0;
    int passCount = 0;
    int moveCount = 0;
    int lastRow = -1;
    int lastCol = -1;
    int lastCaptured = 0;
    int winnerByResign = EMPTY;
    Phase phase = Phase::Playing;
    Score finalScore;
};

/// Hàm kiểm tra nước đặt độc lập: không làm thay đổi bàn cờ hoặc lịch sử truyền vào.
MoveResult tryMove(const Board& board, int turn, int row, int col,
                   const std::vector<Board>& history);

/// Hàm tính điểm diện tích Trung Quốc và hàm phân tích nhóm quân sống/chưa xác định.
Score countArea(const Board& board, int komi2);
Analysis analyzePosition(const Board& board);

/// Lớp quản lý toàn bộ trạng thái và điều khiển ván đấu Cờ Vây (chế độ PvP).
class Game {
public:
    explicit Game(int size = 9, int handicap = 0);

    void newGame(int size, int handicap);
    void reset();
    bool play(int row, int col);
    bool pass();
    bool resume();
    bool resign(int color);
    bool completeScore();

    bool undo();
    bool redo();
    bool canUndo() const;
    bool canRedo() const;
    bool restoreRecord(const std::vector<Event>& record, int cursor);
    
    ScoreCheck checkScore() const;

    const State& state() const { return states_[cursor_]; }
    const State& stateAt(int index) const { return states_.at(index); }
    const std::vector<Event>& record() const { return record_; }
    int cursor() const { return cursor_; }
    int end() const { return static_cast<int>(record_.size()); }

    const Board& board() const { return state().board; }
    int turn() const { return state().turn; }
    int capturedBlack() const { return state().capturedBlack; }
    int capturedWhite() const { return state().capturedWhite; }
    int komi2() const { return komi2_; } /// 13 = 6.5, 1 = 0.5, 2*H - 1 = H - 0.5
    int compensation2() const { return compensation2_; }
    int handicap() const { return handicap_; }
    int passCount() const { return state().passCount; }
    int moveCount() const { return state().moveCount; }
    int lastRow() const { return state().lastRow; }
    int lastCol() const { return state().lastCol; }
    int lastCaptured() const { return state().lastCaptured; }
    int winnerByResign() const { return state().winnerByResign; }
    Phase phase() const { return state().phase; }
    Error lastError() const { return lastError_; }
    std::vector<Board> positions() const;
    int positionCount() const { return static_cast<int>(positions().size()); }
    const Score& finalScore() const { return state().finalScore; }

private:
    void commit(const Event& event, const State& nextState);

    int size_ = 9;
    int handicap_ = 0;
    int komi2_ = 13;
    int compensation2_ = 0;
    std::vector<Event> record_;
    std::vector<State> states_;
    int cursor_ = 0;
    Error lastError_ = Error::None;
};

#endif
