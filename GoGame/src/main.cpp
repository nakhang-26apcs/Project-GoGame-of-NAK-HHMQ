#include "Board.h"
#include "Game.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace {

/// Cắt bỏ khoảng trắng thừa ở hai đầu chuỗi nhập vào.
string trim(const string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

/// Chuyển toàn bộ chuỗi sang chữ thường để xử lý lệnh không phân biệt hoa/thường.
string toLowerStr(string s) {
    for (char& ch : s) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return s;
}

/// Định dạng đơn vị nửa điểm (komi2, black2, white2) thành chuỗi số thực (.0 hoặc .5).
string formatHalfPoints(int halfPoints) {
    int whole = halfPoints / 2;
    bool hasHalf = (abs(halfPoints) % 2) != 0;
    return to_string(whole) + (hasHalf ? ".5" : ".0");
}

/// Trả về tên tiếng Anh của màu quân.
string colorName(int color) {
    if (color == BLACK) return "Black (B)";
    if (color == WHITE) return "White (W)";
    return "None";
}

/// Vẽ bàn cờ ra màn hình Terminal với setw(3) để các cột và hàng thẳng hàng tuyệt đối.
void PrintBoard(const Board& board) {
    /// In hàng chữ cái cột Cờ Vây (A..T bỏ I).
    cout << "\n     ";
    for (int col = 0; col < board.size; ++col) {
        cout << setw(3) << columnToChar(col);
    }
    /// In hàng số thứ tự cột (1..N).
    cout << "\n     ";
    for (int col = 0; col < board.size; ++col) {
        cout << setw(3) << col + 1;
    }
    cout << '\n';

    /// In từng hàng của bàn cờ kèm chỉ số hàng ở hai bên trái/phải.
    for (int row = 0; row < board.size; ++row) {
        cout << setw(3) << row + 1 << "  ";
        for (int col = 0; col < board.size; ++col) {
            int stone = board.at(row, col);
            char symbol = '.';
            if (stone == BLACK) {
                symbol = 'B';
            } else if (stone == WHITE) {
                symbol = 'W';
            } else if (isStarPoint(board.size, row, col)) {
                symbol = '+';
            }
            cout << setw(3) << symbol;
        }
        cout << setw(4) << (board.size - row) << '\n';
    }

    /// In lại hàng chữ cái cột ở cạnh dưới bàn cờ.
    cout << "     ";
    for (int col = 0; col < board.size; ++col) {
        cout << setw(3) << columnToChar(col);
    }
    cout << "\n\n";
}

/// Hiển thị bảng thông số trạng thái trực tiếp trong trận đấu (HUD).
void PrintStatusHUD(const Game& game, int viewCursor, bool isReviewing) {
    const State& st = isReviewing ? game.stateAt(viewCursor) : game.state();
    cout << "====================================================================\n";
    cout << " MODE: PvP (2 Players) | Player 1: White (W) | Player 2: Black (B)\n";
    cout << " Board Size: " << st.board.size << "x" << st.board.size
         << " | Handicap (H): " << game.handicap() << " (Black)"
         << " | White Komi: +" << formatHalfPoints(game.komi2()) << "\n";
    cout << "--------------------------------------------------------------------\n";
    cout << " Move: " << st.moveCount
         << " | Turn: " << colorName(st.turn)
         << " | Consecutive Passes: " << st.passCount << "/2\n";
    cout << " Black Captured: " << st.capturedBlack
         << " | White Captured: " << st.capturedWhite;
    if (st.lastRow >= 0 && st.lastCol >= 0) {
        cout << " | Last Move: " << formatCoord(st.board.size, st.lastRow, st.lastCol)
             << " (" << (st.lastRow + 1) << " " << (st.lastCol + 1) << ")";
    }
    cout << "\n";
    if (isReviewing) {
        cout << " [REVIEW MODE: Viewing step " << viewCursor
             << "/" << game.cursor() << " - Type 'b' to return to current game]\n";
    }
    cout << "====================================================================\n";
}

/// In danh sách 8 nước đi gần nhất để người chơi tiện theo dõi.
void PrintMoveHistory(const Game& game) {
    if (game.cursor() == 0) {
        cout << " Recent Moves: (None)\n";
        return;
    }
    cout << " Recent Moves: ";
    int startIdx = max(0, game.cursor() - 8);
    int moveNum = 0;
    for (int i = 0; i < startIdx; ++i) {
        if (game.record()[i].action == Action::Place || game.record()[i].action == Action::Pass) {
            ++moveNum;
        }
    }
    for (int i = startIdx; i < game.cursor(); ++i) {
        const Event& ev = game.record()[i];
        if (ev.action == Action::Place) {
            ++moveNum;
            cout << "#" << moveNum << ":" << (ev.color == BLACK ? "B" : "W")
                 << "(" << formatCoord(game.board().size, ev.row, ev.col) << ") ";
        } else if (ev.action == Action::Pass) {
            ++moveNum;
            cout << "#" << moveNum << ":" << (ev.color == BLACK ? "B" : "W") << "(Pass) ";
        } else if (ev.action == Action::Resume) {
            cout << "[Resume] ";
        }
    }
    cout << "\n";
}

/// Hiển thị bảng tóm tắt luật chơi khi người dùng gõ lệnh 'rules'.
void PrintRules() {
    cout << "\n==================== GOGAME AREA RULES (SUMMARY) ====================\n"
         << "1. Board & Turn: Play on 9x9, 13x13, or 19x19. Black (B) and White (W)\n"
         << "   place stones on empty intersections. With H = 0 or H = 1, Black plays\n"
         << "   first on an empty board. With H >= 2, H Black stones are placed first\n"
         << "   and White plays the first move.\n"
         << "2. White Komi: H = 0 gets 6.5; H = 1 gets 0.5; H >= 2 gets H - 0.5.\n"
         << "3. Liberties & Captures: Orthogonally connected stones form a group.\n"
         << "   Opponent groups with 0 liberties are captured before checking suicide.\n"
         << "4. Forbidden Moves: Outside board, occupied point, suicide, or Positional\n"
         << "   Superko (repeating any previous board configuration).\n"
         << "5. Chinese Area Scoring: 1 point per stone on the board + 1 point per\n"
         << "   empty intersection surrounded exclusively by that color. Regions touching\n"
         << "   both colors or unresolved groups cannot be assigned to either side.\n"
         << "=====================================================================\n";
}

/// Chuyển mã lỗi từ chối nước đi sang chuỗi thông báo tiếng Anh.
const char* errorMessage(Error error) {
    switch (error) {
    case Error::Outside:
        return "Coordinate located outside the board.";
    case Error::Occupied:
        return "This intersection already has a stone.";
    case Error::Suicide:
        return "Suicide move: your group has no liberties left.";
    case Error::Superko:
        return "This move repeats a previous board position (superko).";
    case Error::NotPlaying:
        return "Game is not in a playing state.";
    default:
        return "Invalid move.";
    }
}

/// Kiểm tra điểm hiện tại theo luật Trung Quốc và xử lý khi còn vùng chưa xác định hoặc chưa tìm được người thắng.
/// Giá trị trả về: 0 = tiếp tục ván đấu hiện tại, 1 = bắt đầu trận mới, 2 = thoát chương trình.
int HandleScoreCheckAndPrompt(Game& game, bool fromTwoPasses) {
    ScoreCheck check = game.checkScore();
    const Score& sc = check.score;
    const Analysis& ana = check.analysis;

    cout << "\n================ CHINESE AREA SCORE CHECK ================\n";
    cout << " * BLACK (B): " << setw(3) << sc.blackStones << " stones + "
         << setw(3) << sc.blackTerritory << " territory = "
         << formatHalfPoints(sc.black2()) << " pts\n";
    cout << " * WHITE (W): " << setw(3) << sc.whiteStones << " stones + "
         << setw(3) << sc.whiteTerritory << " territory + "
         << formatHalfPoints(sc.komi2) << " komi = "
         << formatHalfPoints(sc.white2()) << " pts\n";
    cout << " * Undetermined / neutral empty intersections: "
         << sc.neutral << " (" << sc.undeterminedRegions << " region(s))\n";
    cout << " * Unresolved stone groups (not yet proven alive): "
         << ana.unresolvedGroups << " group(s)\n";
    cout << "----------------------------------------------------------\n";

    /// In nhận định bên đang dẫn trước tạm thời theo điểm hiện tại.
    if (check.currentLeader != EMPTY) {
        int diff2 = abs(sc.black2() - sc.white2());
        cout << " -> Current provisional leader: "
             << (check.currentLeader == BLACK ? "BLACK (B)" : "WHITE (W)")
             << " leads by " << formatHalfPoints(diff2) << " pts.\n";
    } else {
        cout << " -> Current provisional score is tied.\n";
    }

    /// Nếu còn vùng không thể xác định thuộc về bên nào hoặc chưa tìm được người thắng rõ ràng:
    /// thông báo lý do cụ thể và yêu cầu người chơi chọn tiếp tục ván đấu hoặc tạo trận mới.
    if (!check.canDeclareWinner) {
        cout << "\n [!] STATUS: CANNOT DETERMINE A FINAL WINNER YET!\n";
        if (check.boardEmpty) {
            cout << "     Reason: The board is currently empty.\n";
        } else {
            if (check.hasUndeterminedRegion) {
                cout << "     Reason 1: " << sc.neutral
                     << " empty intersection(s) cannot be determined for either side";
                if (!sc.neutralSample.empty()) {
                    cout << " (e.g., ";
                    for (size_t i = 0; i < sc.neutralSample.size(); ++i) {
                        if (i > 0) cout << ", ";
                        cout << formatCoord(game.board().size, sc.neutralSample[i].row, sc.neutralSample[i].col);
                    }
                    cout << ")";
                }
                cout << ".\n";
            }
            if (check.hasUnresolvedGroups) {
                cout << "     Reason 2: " << ana.unresolvedGroups
                     << " stone group(s) are not yet resolved as alive/dead";
                if (!ana.unresolvedSample.empty()) {
                    cout << " (e.g., ";
                    for (size_t i = 0; i < ana.unresolvedSample.size(); ++i) {
                        if (i > 0) cout << ", ";
                        cout << formatCoord(game.board().size, ana.unresolvedSample[i].row, ana.unresolvedSample[i].col);
                    }
                    cout << ")";
                }
                cout << ".\n";
            }
            if (check.currentLeader == EMPTY) {
                cout << "     Reason 3: No winner found because the score is tied.\n";
            }
        }
        cout << " => Please CONTINUE the match to settle undetermined regions or start a NEW match.\n";
        cout << "==========================================================\n";

        while (true) {
            cout << "Enter [c] to continue match, [n] for a new match, [q] to quit: ";
            string choice;
            if (!getline(cin, choice)) return 2;
            choice = toLowerStr(trim(choice));
            if (choice == "c" || choice == "continue" || choice == "resume") {
                if (game.phase() == Phase::ScoringReview) {
                    game.resume();
                }
                cout << "-> Resuming current match.\n";
                return 0;
            }
            if (choice == "n" || choice == "new") {
                return 1;
            }
            if (choice == "q" || choice == "quit") {
                return 2;
            }
            cout << "Invalid input. Please enter c, n, or q.\n";
        }
    }

    /// Trường hợp toàn bộ các vùng đất và nhóm quân đều đã được xác định rõ ràng.
    int winner = sc.winner();
    int diff2 = abs(sc.black2() - sc.white2());
    cout << "\n [OK] ALL REGIONS AND GROUPS ARE RESOLVED!\n";
    cout << " ===> WINNER: " << (winner == BLACK ? "BLACK (B)" : "WHITE (W)")
         << " (Wins by " << formatHalfPoints(diff2) << " pts)\n";
    cout << "==========================================================\n";

    if (fromTwoPasses) {
        game.completeScore();
    }

    while (true) {
        cout << "Enter [c] to continue playing, [n] for a new match, [q] to quit: ";
        string choice;
        if (!getline(cin, choice)) return 2;
        choice = toLowerStr(trim(choice));
        if (choice == "c" || choice == "continue" || choice == "resume") {
            if (game.phase() == Phase::ScoringReview) {
                game.resume();
            }
            return 0;
        }
        if (choice == "n" || choice == "new") {
            return 1;
        }
        if (choice == "q" || choice == "quit") {
            return 2;
        }
        cout << "Invalid input. Please enter c, n, or q.\n";
    }
}

} /// namespace

int main() {
    cout << "      ===== Go Game (Terminal PvP) =====\n";
    cout << "      Developed by naknak and NeOwami\n";

    while (true) {
        int size = 9;
        int handicap = 0;

        /// Vòng lặp thiết lập ván mới: chọn cỡ bàn, chọn số quân chấp và hiển thị bảng Preview.
        while (true) {
            cout << "\n--- NEW MATCH SETUP (PvP) ---\n";
            cout << "Choose size of board (9, 13, 19) [or 'rules' for rules, 'q' to quit]:\n";
            while (true) {
                string line;
                if (!getline(cin, line)) return 0;
                line = toLowerStr(trim(line));
                if (line.empty()) continue;
                if (line == "q" || line == "quit") return 0;
                if (line == "rules") {
                    PrintRules();
                    cout << "\nChoose size of board (9, 13, 19):\n";
                    continue;
                }
                if (line == "9") { size = 9; break; }
                if (line == "13") { size = 13; break; }
                if (line == "19") { size = 19; break; }
                cout << "Invalid input, please enter again (9, 13, or 19):\n";
            }

            int maxHandicap = (size == 9) ? 5 : 9;
            cout << "Number of handicaps (0-" << maxHandicap << ") "
                 << "[0 = None (Komi 6.5), 1 = Komi 0.5, >=2 = Place H Black stones]:\n";
            while (true) {
                string line;
                if (!getline(cin, line)) return 0;
                line = toLowerStr(trim(line));
                if (line.empty()) continue;
                if (line == "q" || line == "quit") return 0;
                if (line.size() == 1 && line[0] >= '0' && line[0] <= ('0' + maxHandicap)) {
                    handicap = line[0] - '0';
                    break;
                }
                cout << "Invalid input, please enter again (0-" << maxHandicap << "):\n";
            }

            /// Hiển thị bảng tóm tắt đầy đủ các chỉ số và bàn cờ Preview trước khi xác nhận vào ván.
            Game previewGame(size, handicap);
            cout << "\n================ PRE-MATCH SUMMARY ================\n";
            cout << " - Mode:            PvP (Player 1: White (W) | Player 2: Black (B))\n";
            cout << " - Board Size:      " << size << "x" << size << "\n";
            cout << " - Handicap Side:   Black (B)\n";
            if (handicap == 0) {
                cout << " - Handicap (H):    0 (No handicap, empty board)\n";
            } else if (handicap == 1) {
                cout << " - Handicap (H):    1 (Reduced White komi, empty board)\n";
            } else {
                cout << " - Handicap (H):    " << handicap << " (" << handicap << " Black stones placed)\n";
            }
            cout << " - First Turn:      " << colorName(previewGame.turn()) << "\n";
            cout << " - White Komi:      +" << formatHalfPoints(previewGame.komi2()) << " pts\n";
            cout << "===================================================\n";
            cout << "Initial Board Preview:";
            PrintBoard(previewGame.board());

            cout << "Start match with these settings? ([Enter/y] Start | [r] Reselect | [q] Quit): ";
            string confirm;
            if (!getline(cin, confirm)) return 0;
            confirm = toLowerStr(trim(confirm));
            if (confirm == "q" || confirm == "quit") return 0;
            if (confirm == "r" || confirm == "reselect" || confirm == "n") continue;
            break;
        }

        Game game(size, handicap);
        bool isReviewing = false;
        int viewCursor = 0;

        /// Vòng lặp điều khiển chính trong ván đấu.
        while (true) {
            const State& activeState = isReviewing ? game.stateAt(viewCursor) : game.state();
            PrintBoard(activeState.board);
            PrintStatusHUD(game, viewCursor, isReviewing);
            PrintMoveHistory(game);

            /// Nếu ván đấu đã kết thúc do có người đầu hàng (Resign).
            if (game.phase() == Phase::Finished && game.winnerByResign() != EMPTY) {
                cout << "\n*** MATCH RESULT: " << colorName(game.winnerByResign())
                     << " WINS BY RESIGNATION! ***\n";
                cout << "Enter [n] for a new match, [reset] to replay same config, [q] to quit: ";
                string cmd;
                if (!getline(cin, cmd)) return 0;
                cmd = toLowerStr(trim(cmd));
                if (cmd == "q" || cmd == "quit") return 0;
                if (cmd == "reset") {
                    game.reset();
                    isReviewing = false;
                    continue;
                }
                if (cmd == "n" || cmd == "new") break;
                continue;
            }

            /// Nếu cả hai bên vừa Pass liên tiếp (2/2) -> Tự động chạy kiểm tra điểm số.
            if (game.phase() == Phase::ScoringReview && !isReviewing) {
                cout << "\n>>> Both players passed consecutively (2/2). Checking score... <<<\n";
                int action = HandleScoreCheckAndPrompt(game, true);
                if (action == 1) break;
                if (action == 2) return 0;
                continue;
            }

            cout << "Commands: <row col> (e.g. 3 6) or <coord> (e.g. D4) | [check] Score check | [p] Pass\n"
                 << "          [u] Undo | [r] Redo | [<]/[>] Review | [b] Back | [resign] Resign | [reset] Reset | [n] New | [q] Quit\n"
                 << "New stone / Command (" << colorName(game.turn()) << "): ";

            string line;
            if (!getline(cin, line)) return 0;
            string raw = trim(line);
            string cmd = toLowerStr(raw);
            if (cmd.empty()) continue;

            if (cmd == "q" || cmd == "quit") return 0;
            if (cmd == "n" || cmd == "new") break;
            if (cmd == "rules" || cmd == "help") {
                PrintRules();
                continue;
            }
            if (cmd == "reset") {
                game.reset();
                isReviewing = false;
                cout << "-> Match reset to initial state.\n";
                continue;
            }

            /// Các lệnh xem lại lịch sử nước đi (Review mode).
            if (cmd == "<" || cmd == "prev") {
                if (!isReviewing) {
                    isReviewing = true;
                    viewCursor = game.cursor();
                }
                if (viewCursor > 0) {
                    --viewCursor;
                } else {
                    cout << "-> Already at the beginning of the match.\n";
                }
                continue;
            }
            if (cmd == ">" || cmd == "next") {
                if (!isReviewing) {
                    cout << "-> Already at the latest move.\n";
                    continue;
                }
                if (viewCursor < game.cursor()) {
                    ++viewCursor;
                    if (viewCursor == game.cursor()) isReviewing = false;
                }
                continue;
            }
            if (cmd == "b" || cmd == "back") {
                isReviewing = false;
                cout << "-> Returned to the current game state.\n";
                continue;
            }

            /// Chặn đặt quân hoặc thao tác sửa ván khi đang ở chế độ xem lại lịch sử.
            if (isReviewing) {
                cout << "-> You are in Review mode. Type 'b' to return to the current state before playing.\n";
                continue;
            }

            /// Lệnh kiểm tra điểm hiện tại (check / score / c).
            if (cmd == "check" || cmd == "score" || cmd == "c") {
                int action = HandleScoreCheckAndPrompt(game, false);
                if (action == 1) break;
                if (action == 2) return 0;
                continue;
            }

            /// Hoàn tác (Undo) và Làm lại (Redo) 1 nước đi.
            if (cmd == "u" || cmd == "undo") {
                if (!game.undo()) {
                    cout << "-> Nothing to undo.\n";
                } else {
                    cout << "-> Undid 1 move.\n";
                }
                continue;
            }
            if (cmd == "r" || cmd == "redo") {
                if (!game.redo()) {
                    cout << "-> Nothing to redo.\n";
                } else {
                    cout << "-> Redid 1 move.\n";
                }
                continue;
            }

            /// Bỏ lượt (Pass).
            if (cmd == "p" || cmd == "pass") {
                int passer = game.turn();
                if (game.pass()) {
                    cout << "-> " << colorName(passer) << " passed ("
                         << game.passCount() << "/2).\n";
                }
                continue;
            }

            /// Xin đầu hàng (Resign): hỏi xác nhận màu quân đầu hàng trong chế độ PvP.
            if (cmd == "resign") {
                cout << "Select side to resign ([b] Black | [w] White | [cancel] Back): ";
                string who;
                if (!getline(cin, who)) return 0;
                who = toLowerStr(trim(who));
                if (who == "b" || who == "black") {
                    game.resign(BLACK);
                } else if (who == "w" || who == "white") {
                    game.resign(WHITE);
                } else {
                    cout << "-> Resignation canceled.\n";
                }
                continue;
            }

            /// Đặt quân: hỗ trợ nhập cả tọa độ chữ-số (VD: "D4") lẫn nhập 2 số hàng cột (VD: "3 6").
            int row = -1, col = -1;
            if (!parseCoord(raw, game.board().size, row, col)) {
                istringstream input(raw);
                int rNum, cNum;
                string extra;
                if ((input >> rNum >> cNum) && !(input >> extra)) {
                    row = rNum - 1;
                    col = cNum - 1;
                } else {
                    cout << "-> Invalid command! Enter two numbers (e.g., 3 6), Go coord (e.g., D4), 'check', 'p', 'u', 'r', 'n', or 'q'.\n";
                    continue;
                }
            }

            if (!game.play(row, col)) {
                cout << "-> [MOVE REJECTED]: " << errorMessage(game.lastError()) << '\n';
            } else {
                cout << "-> Placed stone at " << formatCoord(game.board().size, row, col)
                     << " (" << (row + 1) << " " << (col + 1) << ").";
                if (game.lastCaptured() > 0) {
                    cout << " Captured " << game.lastCaptured() << " stones.";
                }
                cout << '\n';
            }
        }
    }
}
