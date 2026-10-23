#include "Game.h"
#include <stdexcept>

int OtherColor(int color) {
    if (color != BLACK && color != WHITE) {
        throw std::invalid_argument("Color must be BLACK or WHITE");
    }
    return color == BLACK ? WHITE : BLACK;
}

void SetUpHandicap(Board& board, int handicap) {
    const int n = board.size;
    if (n != 9 && n != 13 && n != 19) {
        throw std::invalid_argument("Board size must be 9, 13 or 19");
    }
    const int maxHandicap = n == 9 ? 5 : 9;
    if (handicap < 0 || handicap > maxHandicap) {
        throw std::invalid_argument("Invalid handicap for this board size");
    }
    if (handicap < 2) return;

    const int d = n == 9 ? 2 : 3;
    const int far = n - 1 - d;
    const int mid = (n - 1) / 2;

    board.Set(d, far, BLACK);
    board.Set(far, d, BLACK);
    if (handicap >= 3) board.Set(far, far, BLACK);
    if (handicap >= 4) board.Set(d, d, BLACK);
    if (handicap >= 6) {
        board.Set(mid, far, BLACK);
        board.Set(mid, d, BLACK);
    }
    if (handicap >= 8) {
        board.Set(d, mid, BLACK);
        board.Set(far, mid, BLACK);
    }
    if (handicap == 5 || handicap == 7 || handicap == 9) {
        board.Set(mid, mid, BLACK);
    }
}

Game::Game(int size, int handicap) {
    NewGame(size, handicap);
}

void Game::NewGame(int size, int newHandicap) {
    const int maxHandicap = size == 9 ? 5 : 9;


    Board newBoard(size);
    SetUpHandicap(newBoard, newHandicap);
    std::vector<Board> newBoardPositions(1, newBoard);

    board = newBoard;
    handicap = newHandicap;
    turn = handicap >= 2 ? WHITE : BLACK;
    komi2 = handicap == 0 ? 15 : (handicap == 1 ? 1 : 0);
    compensation2 = handicap >= 2 ? 2 * handicap : 0;
    capturedBlack = capturedWhite = passCount = moveCount = 0;
    lastRow = lastCol = -1;
    lastCaptured = 0;
    winnerByResign = EMPTY;
    phase = Phase(Phase::Playing);
    lastError = Error(Error::None);
    positions.swap(newBoardPositions);
}

MoveResult tryMove(const Board& board, int turn, int row, int col, const std::vector<Board>& history) {
    if (turn != BLACK && turn != WHITE) {
        return {false, Error(Error::NotPlaying), board, 0};
    }
    if (!board.Inside(row, col)) {
        return {false, Error(Error::Outside), board, 0};
    }
    if (board.At(row, col) != EMPTY) {
        return {false, Error(Error::Occupied), board, 0};
    }

    Board trial = board;
    trial.Set(row, col, turn);
    const int enemy = OtherColor(turn);
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    bool processed[19][19]{};
    int capturedNow = 0;

    for (int k = 0; k < 4; ++k) {
        const int rr = row + dr[k];
        const int cc = col + dc[k];
        if (!trial.Inside(rr, cc) || trial.At(rr, cc) != enemy || processed[rr][cc]) {
            continue;
        }
        const Group group = FindGroup(trial, rr, cc);
        for (Point p : group.stones) processed[p.row][p.col] = true;
        if (group.liberties.empty()) {
            for (Point p : group.stones) trial.Set(p.row, p.col, EMPTY);
            capturedNow += static_cast<int>(group.stones.size());
        }
    }

    if (FindGroup(trial, row, col).liberties.empty()) {
        return {false, Error(Error::Suicide), board, 0};
    }
    for (const Board& previous : history) {
        if (trial.SameAs(previous)) {
            return {false, Error(Error::Superko), board, 0};
        }
    }
    return {true, Error(Error::None), trial, capturedNow};
}

bool Game::Play(int row, int col) {
    if (phase.type != Phase::Playing) {
        lastError = Error(Error::NotPlaying);
        return false;
    }
    const MoveResult result = tryMove(board, turn, row, col, positions);
    if (!result.ok) {
        lastError = result.error;
        return false;
    }

    positions.push_back(result.after);
    board = result.after;
    if (turn == BLACK) capturedBlack += result.point_of_capture;
    else capturedWhite += result.point_of_capture;
    turn = OtherColor(turn);
    passCount = 0;
    ++moveCount;
    lastRow = row;
    lastCol = col;
    lastCaptured = result.point_of_capture;
    lastError = Error(Error::None);
    return true;
}

bool Game::Pass() {
    if (phase.type != Phase::Playing || (turn != BLACK && turn != WHITE)) {
        lastError = Error(Error::NotPlaying);
        return false;
    }
    turn = OtherColor(turn);
    ++passCount;
    ++moveCount;
    lastCaptured = 0;
    lastError = Error(Error::None);
    if (passCount == 2) phase = Phase(Phase::ScoringReview);
    return true;
}

bool Game::Resume() {
    if (phase.type != Phase::ScoringReview) {
        lastError = Error(Error::NotPlaying);
        return false;
    }
    phase = Phase(Phase::Playing);
    passCount = 0;
    lastError = Error(Error::None);
    return true;
}

bool Game::Resign(int color) {
    if ((phase.type != Phase::Playing && phase.type != Phase::ScoringReview) ||
        (color != BLACK && color != WHITE)) {
        lastError = Error(Error::NotPlaying);
        return false;
    }
    winnerByResign = OtherColor(color);
    phase = Phase(Phase::Finished);
    lastCaptured = 0;
    lastError = Error(Error::None);
    return true;
}
