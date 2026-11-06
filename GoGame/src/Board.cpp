#include "Board.h"

#include <cctype>
#include <queue>
#include <stdexcept>

namespace {
/// Danh sách nhãn cột chuẩn Cờ Vây (bỏ qua chữ 'I' để tránh nhầm với số 1).
const std::string GO_COLUMNS = "ABCDEFGHJKLMNOPQRST";
} /// namespace

/// Khởi tạo bàn cờ với kích thước hợp lệ (9x9, 13x13 hoặc 19x19).
Board::Board(int boardSize) : size(boardSize) {
    if (size != 9 && size != 13 && size != 19) {
        throw std::invalid_argument("Board size must be 9, 13 or 19");
    }
}

/// Kiểm tra tọa độ (row, col) có nằm trong phạm vi bàn cờ hay không.
bool Board::inside(int row, int col) const {
    return 0 <= row && row < size && 0 <= col && col < size;
}

/// Lấy trạng thái quân cờ tại ô (row, col).
int Board::at(int row, int col) const {
    if (!inside(row, col)) {
        throw std::out_of_range("Point outside board");
    }
    return cells[row][col];
}

/// Đặt hoặc xóa quân cờ tại ô (row, col).
void Board::set(int row, int col, int color) {
    if (!inside(row, col)) {
        throw std::out_of_range("Point outside board");
    }
    cells[row][col] = color;
}

/// So sánh hai bàn cờ có trạng thái quân giống hệt nhau hay không (phục vụ kiểm tra Superko).
bool Board::sameAs(const Board& other) const {
    if (size != other.size) return false;

    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            if (cells[row][col] != other.cells[row][col]) {
                return false;
            }
        }
    }
    return true;
}

/// Kiểm tra bàn cờ hiện tại có đang trống hoàn toàn hay không.
bool Board::isEmpty() const {
    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            if (cells[row][col] != EMPTY) return false;
        }
    }
    return true;
}

/// Tìm chuỗi quân liên thông cùng màu và tất cả các điểm khí của chuỗi đó bằng BFS.
Group findGroup(const Board& board, int row, int col) {
    Group result;
    if (!board.inside(row, col) || board.at(row, col) == EMPTY) {
        return result;
    }

    int color = board.at(row, col);
    bool visitedStone[19][19]{};   /// Đánh dấu các quân cờ đã đưa vào chuỗi.
    bool visitedLiberty[19][19]{}; /// Đánh dấu các ô khí trống đã đếm (tránh đếm trùng).

    /// 4 hướng di chuyển: Lên, Xuống, Trái, Phải.
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    std::queue<Point> q;
    q.push({row, col});
    visitedStone[row][col] = true;

    while (!q.empty()) {
        Point now = q.front();
        q.pop();
        result.stones.push_back(now);

        for (int k = 0; k < 4; ++k) {
            int nr = now.row + dr[k];
            int nc = now.col + dc[k];

            if (!board.inside(nr, nc)) continue;

            /// Nếu ô kề bên cùng màu và chưa duyệt -> thêm vào hàng đợi BFS.
            if (board.at(nr, nc) == color && !visitedStone[nr][nc]) {
                visitedStone[nr][nc] = true;
                q.push({nr, nc});
            }
            /// Nếu ô kề bên đang trống và chưa được tính vào khí -> thêm vào danh sách khí.
            else if (board.at(nr, nc) == EMPTY && !visitedLiberty[nr][nc]) {
                visitedLiberty[nr][nc] = true;
                result.liberties.push_back({nr, nc});
            }
        }
    }

    return result;
}

/// Đổi chỉ số cột (0..18) sang chữ cái cột ('A'..'T' bỏ 'I').
char columnToChar(int col) {
    if (col < 0 || col >= static_cast<int>(GO_COLUMNS.size())) return '?';
    return GO_COLUMNS[col];
}

/// Đổi chữ cái cột sang chỉ số cột (0..18); trả về -1 nếu ký tự không hợp lệ.
int charToColumn(char ch) {
    char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    std::size_t pos = GO_COLUMNS.find(upper);
    if (pos == std::string::npos) return -1;
    return static_cast<int>(pos);
}

/// Đổi tọa độ mảng (row, col) sang ký hiệu Cờ Vây chuẩn (ví dụ: "D4").
std::string formatCoord(int boardSize, int row, int col) {
    if (row < 0 || row >= boardSize || col < 0 || col >= boardSize) {
        return "-";
    }
    int displayRow = boardSize - row;
    return std::string(1, columnToChar(col)) + std::to_string(displayRow);
}

/// Phân tích chuỗi tọa độ người dùng nhập (ví dụ: "D4", "Q16") thành (outRow, outCol).
bool parseCoord(const std::string& text, int boardSize, int& outRow, int& outCol) {
    if (text.size() < 2 || text.size() > 3) return false;
    int col = charToColumn(text[0]);
    if (col < 0 || col >= boardSize) return false;

    int displayRow = 0;
    for (std::size_t i = 1; i < text.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) return false;
        displayRow = displayRow * 10 + (text[i] - '0');
    }
    if (displayRow < 1 || displayRow > boardSize) return false;

    outRow = boardSize - displayRow;
    outCol = col;
    return true;
}

/// Kiểm tra giao điểm (row, col) có phải là điểm sao (Hoshi) trên bàn cờ hay không.
bool isStarPoint(int boardSize, int row, int col) {
    const int d = (boardSize == 9) ? 2 : 3;
    const int far = boardSize - 1 - d;
    const int mid = (boardSize - 1) / 2;
    const bool rMatch = (row == d || row == mid || row == far);
    const bool cMatch = (col == d || col == mid || col == far);
    return rMatch && cMatch;
}
