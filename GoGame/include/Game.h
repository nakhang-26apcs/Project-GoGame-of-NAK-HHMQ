#ifndef GAME_H
#define GAME_H

#include "Board.h"
#include <vector>

struct Phase {
    enum Code { Playing, ScoringReview, Finished };
    Code type;

    Phase(Code value = Playing) : type(value) {}

    const char* message() const {
        switch (type) {
            case Playing:       return "Playing";
            case ScoringReview: return "ScoringReview";
            case Finished:      return "Finished";
        }
        return "Unknown phase";
    }
};

struct Error {
    enum Code { None, Outside, Occupied, Suicide, Superko, NotPlaying };
    Code type;

    Error(Code value = None) : type(value) {}

    const char* message() const {
        switch (type) {
            case None:       return "Khong co loi";
            case Outside:    return "Toa do ngoai ban";
            case Occupied:   return "Vi tri da co quan";
            case Suicide:    return "Nuoc di tu sat";
            case Superko:    return "Lap lai the ban";
            case NotPlaying: return "Khong the di luc nay";
        }
        return "Loi khong xac dinh";
    }
};

struct MoveResult {
    bool ok = false;
    Error error = Error(Error::None);
    Board after;
    int point_of_capture = 0; // So quan doi phuong bi bat boi nuoc dat nay.
};

MoveResult tryMove(const Board& board, int turn, int row, int col,
                   const std::vector<Board>& history);

struct Game {
    Board board;
    int turn = BLACK;
    int capturedBlack = 0; // So quan ma DEN da bat duoc.
    int capturedWhite = 0; // So quan ma TRANG da bat duoc.
    int komi2 = 15;        // Diem * 2: 15 nghia la 7.5 diem.
    int compensation2 = 0;
    int handicap = 0;
    int passCount = 0;
    int moveCount = 0;     // Chi Place/Pass tang so nuoc.
    int lastRow = -1;
    int lastCol = -1;
    int lastCaptured = 0;
    int winnerByResign = EMPTY;
    Phase phase = Phase(Phase::Playing);
    Error lastError = Error(Error::None);

    std::vector<Board> positions;

    Game(int size, int handicap);

    void NewGame(int size, int handicap);
    bool Play(int row, int col);
    bool Pass();
    bool Resume();
    bool Resign(int color);
};

#endif
