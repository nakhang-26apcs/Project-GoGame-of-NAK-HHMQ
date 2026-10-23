#ifndef GAME_H
#define GAME_H

#include "Board.h"

#include <vector>

enum class Phase { Playing, ScoringReview, Finished };
enum class Error { None, Outside, Occupied, Suicide, Superko, NotPlaying };

struct MoveResult {
    bool ok;
    Error error;
    Board after;    // Ban thu sau nuoc di. Nuoc sai: bang ban ban dau.
    int captured;
};

// Ham kiem tra doc lap: khong sua Board hoac history truyen vao.
MoveResult tryMove(const Board& board, int turn, int row, int col,
                   const std::vector<Board>& history);

class Game {
public:
    Game(int size = 9, int handicap = 0);

    void newGame(int size, int handicap);
    bool play(int row, int col);
    bool pass();
    bool resume();
    bool resign(int color);

    const Board& board() const { return board_; }
    int turn() const { return turn_; }
    int capturedBlack() const { return capturedBlack_; }
    int capturedWhite() const { return capturedWhite_; }
    int komi2() const { return komi2_; } // So don vi nua diem: 15 = 7.5.
    int compensation2() const { return compensation2_; }
    int handicap() const { return handicap_; }
    int passCount() const { return passCount_; }
    int moveCount() const { return moveCount_; }
    int lastRow() const { return lastRow_; }
    int lastCol() const { return lastCol_; }
    int lastCaptured() const { return lastCaptured_; }
    int winnerByResign() const { return winnerByResign_; } // 0 = chua co.
    Phase phase() const { return phase_; }
    Error lastError() const { return lastError_; }
    int positionCount() const { return static_cast<int>(positions_.size()); }

private:
    Board board_;
    int turn_ = BLACK;
    int capturedBlack_ = 0;
    int capturedWhite_ = 0;
    int komi2_ = 15;
    int compensation2_ = 0;
    int handicap_ = 0;
    int passCount_ = 0;
    int moveCount_ = 0;
    int lastRow_ = -1;
    int lastCol_ = -1;
    int lastCaptured_ = 0;
    int winnerByResign_ = EMPTY;
    Phase phase_ = Phase::Playing;
    Error lastError_ = Error::None;

    // Ban luc bat dau + ban sau moi nuoc DAT hop le. Pass khong them ban.
    std::vector<Board> positions_;
};

#endif
