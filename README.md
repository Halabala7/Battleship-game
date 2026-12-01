# 🚢 Battleship Game (C++) – Console Project

## Project Overview

This project is a console-based Battleship game written in C++ during my first year of studies at the Silesian University of Technology. 
The primary objective of this project was to practice **Object-Oriented Programming (OOP)** concepts, understand its core advantages, and establish a solid architectural foundation for future scalability and documentation.

The game features a Single-Player mode where the user competes against a basic **SI** that utilizes a randomized attack system and automated ship placement.

---

## Technologies & Concepts

- **Programming Language**: C++
- **Environment**: Console Application
- **Applied Paradigms**:
  - Object-Oriented Programming (OOP)
  - **Inheritance** (`Player` base class, derived `Human` and `AI` classes)
  - **Polymorphism** (Virtual functions handling player turns and moves)
  - **Encapsulation** (Ships and boards managing their internal states securely)
- **Modular Code Structure** split into logical classes: `Game`, `Player`, `Board`, `Ship`, `Human`, `AI`

---

## Building & Running

The game is a single translation unit and builds with any C++17 compiler.

**GCC / MinGW / Clang**
```bash
g++ -std=c++17 -Wall -Wextra -o statki main.cpp
./statki
```

**MSVC (Developer Command Prompt)**
```bat
cl /std:c++17 /EHsc main.cpp /Fe:statki.exe
statki.exe
```

The `statki.cbp` project file can also be opened directly in Code::Blocks.

### Command-line options

| Option | Description |
|--------|-------------|
| `--seed N` | use a fixed random seed (reproducible games and tests) |
| `--color` | force colored output even when stdout is not a terminal |
| `--save-file PATH` | file used to save and load the game (default: `statki_save.txt`) |
| `--no-color` | disable colors (the `NO_COLOR` environment variable works too) |

Colors are enabled automatically when the game runs in a terminal (on Windows the console's virtual terminal mode is switched on).

### Tests

```bash
bash tests/smoke_test.sh ./statki
```

---

## Game Modes

- [x] Player vs AI  
- [x] Player vs Player (local hot-seat)

### AI difficulty

- **Easy** – shoots at random cells it has not tried yet.
- **Hard** – hunts on a checkerboard pattern, follows up every hit along the ship's line and skips cells next to sunk ships (ships can never touch).

### Saving the game

Type `zapisz` instead of a coordinate during your turn to save the game and return to the main menu. Choose **[3] wczytaj zapisana gre** in the menu to continue it later.

### Board legend

| Symbol | Meaning |
|:------:|---------|
| `.` | unknown / water |
| `o` | your ship |
| `x` | hit |
| `#` | sunk ship |
| `-` | miss |

---

## Roadmap & Future Features

The project is slated for further development with the following enhancements:

- [x] Manual ship placement for the human player.
- [x] Local hot-seat multiplayer mode (Player vs Player).
- [x] Enhanced AI algorithms (implementing hunting/strategic attack logic).
- [x] Game state save and load system (File I/O).
- [x] Interactive terminal menu and mode selection interface.
- [x] Improved visual board representation using terminal colors (ANSI escape codes).

---

## Key Takeaways & Skills Earned

- Designing robust class hierarchies and leveraging inheritance effectively.
- Separating core game logic from the user interface (UI/Console output).
- Creating clean, maintainable, and highly extensible code architecture.
- Writing technical documentation and managing structured project roadmaps.
