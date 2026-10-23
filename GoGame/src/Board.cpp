#include "Board.h"

#include <queue>
#include <stdexcept>

Board::Board(int boardSize) : size(boardSize) {
    if (size != 9 && size != 13 && size != 19) {
        throw std::invalid_argument("Board size must be 9, 13 or 19");
    }
}

bool Board::inside(int row, int col) const {
    return 0 <= row && row < size && 0 <= col && col < size;
}

int Board::at(int row, int col) const {
    if (!inside(row, col)) throw std::out_of_range("Point outside board");
    return cells[row][col];
}

void Board::set(int row, int col, int color) {
    if (!inside(row, col)) throw std::out_of_range("Point outside board");
    cells[row][col] = color;
}

bool Board::sameAs(const Board& other) const {
    if (size != other.size) return false;
    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            if (cells[row][col] != other.cells[row][col]) return false;
        }
    }
    return true;
}

Group findGroup(const Board& board, int row, int col) {
    Group result;
    if (!board.inside(row, col) || board.at(row, col) == EMPTY) return result;

    const int color = board.at(row, col);
    bool visitedStone[19][19]{};
    bool visitedLiberty[19][19]{};
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    std::queue<Point> q;
    q.push({row, col});
    visitedStone[row][col] = true;

    while (!q.empty()) {
        Point now = q.front();
        q.pop();
        result.stones.push_back(now);

        for (int k = 0; k < 4; k++) {
            int nextRow = now.row + dr[k];
            int nextCol = now.col + dc[k];
            if (!board.inside(nextRow, nextCol)) continue;

            if (board.at(nextRow, nextCol) == color &&
                !visitedStone[nextRow][nextCol]) {
                visitedStone[nextRow][nextCol] = true;
                q.push({nextRow, nextCol});
            } else if (board.at(nextRow, nextCol) == EMPTY &&
                       !visitedLiberty[nextRow][nextCol]) {
                visitedLiberty[nextRow][nextCol] = true;
                result.liberties.push_back({nextRow, nextCol});
            }
        }
    }
    return result;
}
