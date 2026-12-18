# GoGame

Play Go with a friend on one computer or against the AI. Choose a 9×9, 13×13 or 19×19 board.

**Group 52 · 26A02**

[Nguyen Anh Khang](https://github.com/nakhang-26apcs) (26125032) and [Hoang Ho Minh Quang](https://github.com/HoangHoMinhQuang) (26125064)

## 1. Extract the source

If you received multiple source ZIPs, extract them into the same folder and merge their `GoGame` folders. Before building, check that `GoGame/` contains these files and folders.

```text
GoGame/
  CMakeLists.txt
  README.md
  src/       include/
  assets/    (classic, naruto, batman)
```

## 2. Build and run

The project uses C++17, CMake 3.21+ and Qt 6 Desktop with Widgets, Concurrent, Multimedia and SVG. Install these tools once. The source package does not include Qt or a prebuilt game.

### Option A — Qt Creator

1. If needed, use the [Qt installer](https://doc.qt.io/qtcreator/creator-how-to-install.html) to install Qt Creator, a Qt 6 Desktop kit, Qt Multimedia, Qt SVG, CMake and Ninja. On Windows, select the matching MinGW compiler.
2. Open `GoGame/CMakeLists.txt` in Qt Creator. Select the Desktop kit and click **Configure Project**.
3. Run **Gogame**. CMake copies the images and sounds automatically.

### Option B — Terminal

Open a terminal in `GoGame/`, next to this README. Choose the setup for your system, then run the two build commands below.

**Windows (PowerShell)** — Use the Qt MinGW kit. Replace the example paths with your installed versions.

```powershell
$env:CMAKE_PREFIX_PATH = "C:\Qt\6.12.0\mingw_64"
$env:Path = "$env:CMAKE_PREFIX_PATH\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;$env:Path"
```

**Ubuntu 24.04**

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-multimedia-dev qt6-svg-dev
```

**macOS** — Use Homebrew with Xcode Command Line Tools installed.

```sh
brew install qt cmake ninja
export CMAKE_PREFIX_PATH="$(brew --prefix)"
```

**Build on any system** in the same terminal.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
```

| System | Run |
| --- | --- |
| Windows | `.\build\Gogame.exe` |
| Linux | `./build/Gogame` |
| macOS | `open build/Gogame.app` |

## 3. Try the game

- Choose **New Game → Two Players → Start**. Press **T**, type **C7** and press **Enter**. A black stone should appear at C7. You can also click an intersection.
- Select **Pass** twice to review the score. Choose **Resume Play** if the result is still uncertain.
- Use **Menu → Save Game** or **Load Game** for JSON files. Open **Rules** for more help.
