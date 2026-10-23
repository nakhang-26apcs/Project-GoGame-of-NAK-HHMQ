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
    bool inside(int row, int col) const;
    int at(int row, int col) const;
    void set(int row, int col, int color);
    bool sameAs(const Board& other) const;
};
Group findGroup(const Board& board, int row, int col);

#endif
