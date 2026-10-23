#ifndef BOARD_H
#define BOARD_H

#include <vector>
const int EMPTY = 0;
const int BLACK = 1;
const int WHITE = 2;

struct Point {
    int row;
    int col;
};

struct Group {
    std::vector<Point> stones;
    std::vector<Point> liberties; 
};

struct Board {
    int size;
    int cells[19][19]{};

    explicit Board(int boardSize = 9);
    bool Inside(int row, int col) const;
    int At(int row, int col) const;
    void Set(int row, int col, int color);
    bool SameAs(const Board& other) const;
};
Group FindGroup(const Board& board, int row, int col);

#endif
