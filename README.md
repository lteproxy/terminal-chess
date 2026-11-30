# terminal chess

this is a small chess game i am building in C++. the board sits in the middle. the move box is on the left and the move history is on the right. you can type a move or click a piece and then the square you want to move it to. i wanted it to feel a bit like an old pc game while still playing by the real chess rules.

this is my new personal project. i have spent a lot of time on it and learned a lot about C++ and Linux along the way. it is still a work in progress.

## what it can do

you can enter moves in SAN or UCI.

you can also click one of your pieces and then click where you want it to go.

it handles check, checkmate, stalemate, castling, en passant and promotion.

you can undo moves, restart a game and claim a draw.

fivefold repetition, the 75 move rule and insufficient material end the game automatically.

captured pieces, the last move and the move history stay visible while you play.

## what you need

you need Arch Linux, a C++20 compiler, CMake and SDL2. the chess rules come from a small library included with the project.

on Arch Linux you can install the build tools with this command.

```sh
sudo pacman -S --needed base-devel cmake sdl2
```

## getting started

run this from the project folder. it builds the game and opens the window.

```sh
./run.sh
```

the first build can take a little while. after that the script only rebuilds what changed.

if you want to play in the terminal without the window use this.

```sh
./run.sh --terminal-only
```

you can also build it yourself.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/terminal-chess
```

## playing

type a move in the box on the left and press enter. you can use SAN or UCI.

```text
e3
Nf3
O-O
e2e4
```

the piece letters in SAN stay uppercase. the commands are lowercase.

you can type these commands into the same box.

| command | what it does |
| --- | --- |
| `help` | shows the commands and move formats. |
| `board` | prints the board in the terminal. |
| `moves` or `history` | shows the move history. |
| `undo` | takes back the last move. |
| `restart` | starts a new game. |
| `fen` | shows the current position. |
| `status` | shows whose turn it is and the game result. |
| `claim` | claims a draw if the position allows it. |
| `claim <move>` | checks a move for a 50 move or repetition draw claim. |
| `quit` | closes the game. |

## build and test

these commands build the game and run the rule tests.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## how it is put together

`src/game.cpp` keeps the board and game rules. `src/commands.cpp` handles moves and commands. `src/gui.cpp` draws the board and the two side panels. the gui asks the game state which moves are legal instead of keeping a second set of chess rules.

the rules and move notation come from [chess-library](https://github.com/Disservin/chess-library). SDL2 draws the window. the library and its license are in `third_party/chess-library`.

## license

the project uses the MIT license. the chess library has its own MIT license.

some of the wording in this documentation was written with help from AI.
