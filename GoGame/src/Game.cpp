#include "Game.h"

#include <stdexcept>

namespace {
int otherColor(int color) { return color == BLACK ? WHITE : BLACK; }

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

    // CN-APP-v2: H=5,7,9 co tam; H=6,8 khong co tam.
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
} // namespace

Game::Game(int size, int handicap) { newGame(size, handicap); }

void Game::newGame(int size, int handicap) {
    if (size != 9 && size != 13 && size != 19) {
        throw std::invalid_argument("Invalid board size");
    }
    const int maxHandicap = size == 9 ? 5 : 9;
    if (handicap < 0 || handicap > maxHandicap) {
        throw std::invalid_argument("Invalid handicap level");
    }
    Board fresh(size);
    setupHandicap(fresh, handicap);

    board_ = fresh;
    handicap_ = handicap;
    turn_ = handicap >= 2 ? WHITE : BLACK;
    komi2_ = handicap == 0 ? 15 : (handicap == 1 ? 1 : 0);
    compensation2_ = handicap >= 2 ? 2 * handicap : 0;
    capturedBlack_ = capturedWhite_ = passCount_ = moveCount_ = 0;
    lastRow_ = lastCol_ = -1;
    lastCaptured_ = winnerByResign_ = EMPTY;
    phase_ = Phase::Playing;
    lastError_ = Error::None;
    positions_.clear();
    positions_.push_back(board_);
}

MoveResult tryMove(const Board& board, int turn, int row, int col,
                   const std::vector<Board>& history) {
    if (turn != BLACK && turn != WHITE) return {false, Error::NotPlaying, board, 0};
    if (!board.inside(row, col)) return {false, Error::Outside, board, 0};
    if (board.at(row, col) != EMPTY) return {false, Error::Occupied, board, 0};

    Board trial = board; // Quan trong: moi kiem tra dien ra tren ban sao.
    trial.set(row, col, turn);
    const int enemy = otherColor(turn);
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    bool processed[19][19]{};
    int capturedNow = 0;

    // Nuoc di co the cham nhieu quan cua CUNG mot nhom: khong dem lap.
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

    // Phai bat quan dich TRUOC khi kiem tra tu sat cua minh.
    if (findGroup(trial, row, col).liberties.empty()) {
        return {false, Error::Suicide, board, 0};
    }

    // Positional superko: so ban quan, khong kem luot nguoi di.
    for (const Board& oldBoard : history) {
        if (trial.sameAs(oldBoard)) return {false, Error::Superko, board, 0};
    }

    return {true, Error::None, trial, capturedNow};
}

bool Game::play(int row, int col) {
    lastError_ = Error::None;
    if (phase_ != Phase::Playing) { lastError_ = Error::NotPlaying; return false; }
    MoveResult move = tryMove(board_, turn_, row, col, positions_);
    lastError_ = move.error;
    if (!move.ok) return false;

    // Moi kiem tra da qua: commit mot lan vao van that.
    board_ = move.after;
    if (turn_ == BLACK) capturedBlack_ += move.captured;
    else capturedWhite_ += move.captured;
    lastCaptured_ = move.captured;
    lastRow_ = row;
    lastCol_ = col;
    moveCount_++;
    passCount_ = 0;
    turn_ = otherColor(turn_);
    positions_.push_back(board_);
    return true;
}

bool Game::pass() {
    if (phase_ != Phase::Playing) return false;
    passCount_++;
    moveCount_++;
    turn_ = otherColor(turn_);
    if (passCount_ == 2) phase_ = Phase::ScoringReview;
    return true;
}

bool Game::resume() {
    if (phase_ != Phase::ScoringReview) return false;
    phase_ = Phase::Playing;
    passCount_ = 0;
    return true;
}

bool Game::resign(int color) {
    if (phase_ == Phase::Finished || (color != BLACK && color != WHITE)) return false;
    winnerByResign_ = otherColor(color);
    phase_ = Phase::Finished;
    return true;
}
