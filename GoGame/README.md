# GoGame

A GoGame application written in C++17 and Qt 6. Play **Two Players** on one computer or **Play vs AI** (Easy, Medium, Hard) on a 9×9, 13×13, or 19×19 board, with full capture/suicide/Superko rules, area scoring, Undo/Redo, JSON save/load, customizable themes, and sound effects.

**CS160 · Introduction to Programming · 26A02 · Group 52**  
[Nguyen Anh Khang](https://github.com/nakhang-26apcs) (26125032) & [Hoang Ho Minh Quang](https://github.com/HoangHoMinhQuang) (26125064)

## 1. Extract and Verify the Project Folder

If you downloaded multiple submission ZIP parts, extract all parts into the **same folder** and merge their `GoGame/` directories. Before building, verify that the extracted submission contains:

```text
GoGame/
  CMakeLists.txt
  README.md
  run_macos_ui.sh
  include/
  src/
  assets/
docs/
videos/
tests/
tutorial/QtMini/
```

## 2. Requirements

- **C++17 compiler** (Apple Clang / GCC / MinGW-w64 / MSVC)
- **CMake 3.21+**
- **Qt 6 Desktop** with modules: `Widgets`, `Concurrent`, `Multimedia`, `Svg`

> The source package does not include Qt or prebuilt binaries. Install Qt 6 once using one of the options below.

## 3. Build and Run

### Option A — Qt Creator (Windows, macOS, Linux)

1. Install Qt Creator and a **Qt 6 Desktop** kit (including **Qt Multimedia**, **Qt SVG**, **CMake**, and **Ninja**; on Windows select the matching **MinGW** compiler) via the [Qt Online Installer](https://doc.qt.io/qtcreator/creator-how-to-install.html).
2. Open `GoGame/CMakeLists.txt` in Qt Creator, select your Qt 6 Desktop kit, and click **Configure Project**.
3. Click **Run** (target `Gogame`). CMake automatically copies `assets/` next to the executable.

### Option B — Terminal

Open a terminal inside `GoGame/` (the folder containing `CMakeLists.txt`).

#### macOS (Apple Silicon & Intel)

Requires Xcode Command Line Tools (`xcode-select --install`) and [Homebrew](https://brew.sh/).

1. Install CMake and Qt 6:
   ```bash
   brew install qt cmake
   ```
2. Build and run using Unix Makefiles (built into macOS; Ninja is not required):
   ```bash
   cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)" -DCMAKE_BUILD_TYPE=Release
   cmake --build build --target Gogame --parallel 4
   open build/Gogame.app
   ```
   *(Or run `./build/Gogame.app/Contents/MacOS/Gogame` directly if you want terminal logs. You can also run `bash run_macos_ui.sh` as a shortcut once Qt 6 is on `CMAKE_PREFIX_PATH`.)*

#### Windows (PowerShell + Qt MinGW)

Replace the example Qt path below with your installed Qt 6 version and MinGW folder:

```powershell
$qt = "C:\Qt\6.12.0\mingw_64"
$tools = "C:\Qt\Tools"
$env:CMAKE_PREFIX_PATH = $qt
$env:Path = "$qt\bin;$tools\mingw1310_64\bin;$tools\CMake_64\bin;$tools\Ninja;$env:Path"

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target Gogame --parallel 4
.\build\Gogame.exe
```

#### Ubuntu 24.04 LTS (Linux)

1. Install compiler, CMake, OpenGL headers, and Qt 6 development packages:
   ```bash
   sudo apt update
   sudo apt install build-essential cmake libgl1-mesa-dev qt6-base-dev qt6-multimedia-dev qt6-svg-dev
   ```
2. Build and run:
   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --target Gogame --parallel 4
   ./build/Gogame
   ```

## 4. How to Play

### Starting a Match
- Click **New Game** from the lobby (or **Menu → New Game** during a match).
- Choose **Two Players** (Player 1 = White, Player 2 = Black) or **Play vs AI** (select your stone color and difficulty: **Easy**, **Medium**, or **Hard**).
- Choose board size (**9×9**, **13×13**, or **19×19**) and **Handicap** (`0–5` on 9×9; `0–9` on 13×13 and 19×19):
  - `H = 0`: Empty board, Black moves first, White komi `6.5`.
  - `H = 1`: Empty board, Black moves first, White komi `0.5`.
  - `H ≥ 2`: `H` fixed black handicap stones, White moves first, White komi `H − 0.5`.
- Click **Start**. If AI has the first turn, it moves automatically.

### Loading an Existing Match
- Click **Load Game** from the lobby (or **Menu → Load Game** during an active match).
- In the file dialog, select any saved `.json` match file (including sample positions in `tests/positions/` such as `S1.json`–`S8.json`).
- If you are currently in a match with unsaved changes, choose **Save**, **Don't Save**, or **Cancel** when prompted.
- The game restores the board, full move history (including any Redo continuation), capture counts, turn, and AI pause state. If the loaded match is paused on the AI's turn, click **Resume AI** to let the AI move.

### Placing Stones & Controls
- **Mouse:** Left-click any empty intersection to place a stone.
- **Keyboard:** Press **T**, type a Go coordinate such as `C7` (columns skip `I`; row `1` is at the bottom), and press **Enter**.
- **Rules enforced automatically:** Group liberties, stone captures, suicide prevention (captures resolve first), and positional Superko (repeating an earlier board state on the active branch is rejected with a warning, keeping the current turn).

### Scoring, Pass & Resign
- Click **Pass** to pass your turn.
- After **two consecutive passes**, the game evaluates area scoring (stones + enclosed territory + White's komi).
  - If the leader's advantage holds even under worst-case unsettled stones and neutral points, the match finishes automatically and displays the final score.
  - If the outcome could still change, the game enters score review; click **Resume Play** to continue.
- Click **Resign** (and confirm) to concede the match to the opponent.

### History, Undo/Redo, Save & Load
- **Move history:** Click any entry in the move list to inspect that board state; click **Back to Game** to return to the live board.
- **Undo / Redo:** Step backward and forward through moves and passes. Playing a new legal move after Undo replaces the old continuation. If Undo/Redo gives the AI the turn, click **Resume AI** when ready.
- **Reset:** Restores the current match's initial board size and handicap.
- **Save / Load:** Use **Menu → Save Game** or **Menu → Load Game** to save or restore `.json` match files (including full move history, Redo branch, turn, and AI pause state). Leaving a match with unsaved changes prompts **Save**, **Don't Save**, or **Cancel**.

### Customization & Rules
- Open **Settings** to switch themes (**Classic**, **Naruto**, **Batman**, or **Custom** to mix board and stone sets), adjust separate **Music** and **Sound Effects** volumes (`0–100`), toggle individual sound categories (Place, Capture, Score), or click **Exit Game**. All preferences persist via `QSettings`.
- Click **Rules** (in the lobby or under **Menu**) to view the in-game rules reference.

## 5. Contact & Support

If you encounter any build or runtime issues, please contact the developers:

- **Nguyễn Anh Khang** (26125032) — Core rules, scoring, AI & macOS build · GitHub: [@nakhang-26apcs](https://github.com/nakhang-26apcs)
- **Hoàng Hồ Minh Quang** (26125064) — Qt UI, save/load, themes & audio · GitHub: [@HoangHoMinhQuang](https://github.com/HoangHoMinhQuang)

