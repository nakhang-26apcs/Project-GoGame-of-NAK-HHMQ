#include <Game.h>
#include <Board.h>

#include<iostream>
#include<string> 
#include<iomanip> 
#include<sstream>
using namespace std;
void PrintBoard(const Board& board) {
    cout<<"\n     ";
    for(int col=0;col<board.size;++col){
        cout<<setw(3)<<col+1;
    }
    cout<<'\n';
    for(int row=0;row<board.size;++row){
        cout<<setw(3)<<row+1<<"  ";
        for(int col=0;col<board.size;++col){
            int stone=board.at(row, col);
            char symbol= stone==BLACK? 'B' : (stone==WHITE ?'W':'.');
            cout<<setw(3)<<symbol;
        }
        cout<<'\n';
    }
    cout<<'\n';
}

const char* errorMessage(Error error){
    switch (error) {
    case Error::Outside: return "Coordinate located outside the board.";
    case Error::Occupied: return "This intersection already has stone.";
    case Error::Suicide: return "Suicide move: your group has no liberties left.";
    case Error::Superko: return "This move repeats a previous board position (superko).";
    case Error::NotPlaying: return "Game is not in a playing state yet.";
    default: return "Invalid move.";
    }
}
int main() {
    cout << "      =====Go Game=====        \n";
    cout << "Developed by naknak and NeOwami\n";
    while (true) {
        int Size;
        cout << "Choose size of board (9, 13, 19):\n";
        while (true) {
            string type;
            if (!(cin >> type)) return 0;

            if (type == "9") {
                Size = 9;
                break;
            } else if (type == "13") {
                Size = 13;
                break;
            } else if (type == "19") {
                Size = 19;
                break;
            } else {
                cout << "Invalid input, please enter again:\n";
            }
        }

        int max_handicap = (Size == 9) ? 5 : 9;
        int handicap = 0;
        cout << "Number of handicaps (0-" << max_handicap << "):\n";

        while (true) {
            string type;
            if (!(cin >> type)) return 0;

            if (type.size() == 1 &&
                type[0] >= '0' &&
                type[0] <= '0' + max_handicap) {
                handicap = type[0] - '0';
                break;
            } else {
                cout << "Invalid input, please enter again:\n";
            }
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        Game game(Size, handicap);

        while (true) {
            PrintBoard(game.board());

            if (game.phase() == Phase::ScoringReview) {
                cout << "Both players passed. This version cannot count the score.\n"
                     << "c to continue, n for a new match, q to quit: ";
            } else {
                cout << "Turn "
                     << (game.turn() == BLACK ? "Black (B)" : "White (W)")
                     << " | Black captured " << game.capturedBlack()
                     << ", White captured " << game.capturedWhite()
                     << " stones\n"
                     << "New stone: ";
            }

            string line;
            if (!getline(cin, line)) return 0;

            if (line == "q") return 0;
            if (line == "n") break;

            if (game.phase() == Phase::ScoringReview) {
                if (line == "c") {
                    game.resume();
                } else {
                    cout << "Enter c, n or q.\n";
                }
                continue;
            }

            if (line == "p") {
                game.pass();
                continue;
            }

            istringstream input(line);
            int row, col;
            string extra;

            if (!(input >> row >> col) || (input >> extra)) {
                cout << "Enter two numbers, for example: 3 6.\n";
                continue;
            }

            if (!game.play(row - 1, col - 1)) {
                cout << errorMessage(game.lastError()) << '\n';
            } else if (game.lastCaptured() > 0) {
                cout << "Captured " << game.lastCaptured() << " stones.\n";
            }
        }
    }
}