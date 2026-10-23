#ifndef BOARD_H
#define BOARD_H

#include <vector>

// Quy uoc: 0 = trong, 1 = Den, 2 = Trang.
const int EMPTY = 0;
const int BLACK = 1;
const int WHITE = 2;

struct Point {
    int row;
    int col;
};

struct Group {
    std::vector<Point> stones;     // Cac quan trong mot nhom.
    std::vector<Point> liberties;  // Cac o khi KHONG trung nhau.
};

struct Board {
    int size;
    int cells[19][19]{}; // Mang 2 chieu quen thuoc trong lap trinh thi dau.

    explicit Board(int boardSize = 9);
    bool inside(int row, int col) const;
    int at(int row, int col) const;
    void set(int row, int col, int color);
    bool sameAs(const Board& other) const;
};

// BFS: tu mot quan, tim quan cung mau noi 4 huong va tat ca khi cua nhom.
Group findGroup(const Board& board, int row, int col);

#endif
