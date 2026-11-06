#ifndef BOARD_H
#define BOARD_H

#include <string>
#include <vector>

/// Quy ước giá trị ô trên bàn cờ: 0 = Trống, 1 = Quân Đen, 2 = Quân Trắng.
const int EMPTY = 0;
const int BLACK = 1;
const int WHITE = 2;

/// Cấu trúc lưu tọa độ (hàng, cột) trên mảng 2 chiều (tính từ 0 đến size - 1).
struct Point {
    int row;
    int col;
};

/// Cấu trúc lưu một chuỗi quân liên thông và danh sách các điểm khí của chuỗi đó.
struct Group {
    std::vector<Point> stones;     /// Danh sách các quân cùng màu nối liền nhau.
    std::vector<Point> liberties;  /// Danh sách các ô trống kề chuỗi (không trùng nhau).
};

/// Cấu trúc biểu diễn bàn cờ Cờ Vây.
struct Board {
    int size;
    int cells[19][19]{}; /// Mảng 2 chiều lưu trạng thái các giao điểm trên bàn cờ.

    explicit Board(int boardSize = 9);
    bool inside(int row, int col) const;
    int at(int row, int col) const;
    void set(int row, int col, int color);
    bool sameAs(const Board& other) const;
    bool isEmpty() const;
};

/// Thuật toán BFS: từ một quân cờ, tìm toàn bộ chuỗi quân cùng màu nối 4 hướng và đếm số khí.
Group findGroup(const Board& board, int row, int col);

/// Các hàm hỗ trợ quy đổi tọa độ Cờ Vây (cột A..T bỏ chữ I, hàng 1..N tính từ dưới lên) <-> (row, col).
char columnToChar(int col);
int charToColumn(char ch);
std::string formatCoord(int boardSize, int row, int col);
bool parseCoord(const std::string& text, int boardSize, int& outRow, int& outCol);
bool isStarPoint(int boardSize, int row, int col);

#endif
