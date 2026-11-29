# Pokémon Arena

A text-based strategy battle game written in C played on a 10 x 10 board. Two players control teams of unique Pokémon, moving across the grid, switching active Pokémon, and using moves with range and type-effectiveness mechanics.

## Project Structure

- `main.c` — Entry point, game loop orchestration (`game`), and memory cleanup (`freeMemory`).
- `init.c` — File parsing and initialization for types, moves, Pokémon, and players (`initializeTypes`, `initializeMoves`, `initializePokemons`, `initialize`), along with cleanup helpers.
- `board.c` — Board rendering (`printBoard`) and Manhattan distance calculation (`calculateDistance`).
- `round.c` — Round execution, player input handling, movement/switch/attack ordering, and battle logging (`round`).
- `combat.c` — Damage calculation and HP updates (`applyDamage`).
- `game.h` — Struct definitions, enums, constants, and function prototypes.
- `types.txt`, `moves.txt`, `pokemon.txt` (or `pokemons.txt`) — Input data files used to populate game entities at startup.

## Compilation

Compile all `.c` source files with strict C11 warnings enabled:

```bash
gcc -Wall -Wextra -Werror -std=c11 *.c -o project
```

*(Note: Do not commit the compiled executable such as `project` or `pokemon_arena.exe` to the repository.)*

## Running the Game

Make sure the data files (`types.txt`, `moves.txt`, and `pokemon.txt` / `pokemons.txt`) are in the same directory as the compiled binary, then run:

```bash
./project
```

On Windows (PowerShell), if built as `pokemon_arena.exe`:

```powershell
.\pokemon_arena.exe
```

## Gameplay Overview

- **Board & Positions:** The arena is $10 \times 10$ (`x` from `0` to `9` horizontally, `y` from `0` to `9` vertically). Player 1 starts at `(0, 4)` and Player 2 starts at `(9, 4)`.
- **Turn Actions:** Each round, both players choose an action:
  1. **Attack:** Select one of the active Pokémon's four moves. Hits only if the Manhattan distance to the opponent is within the move's range.
  2. **Change Pokemon:** Switch to another Pokémon in the party with `currentHP > 0` at the current position.
  3. **Move:** Choose target `(x, y)` coordinates inside the board, unoccupied by the opponent, and within a Manhattan distance of `1` to `3`.
- **Resolution Order:** Switches happen first, followed by movements (faster Pokémon moves first; if the slower Pokémon's target becomes occupied by the opponent, its move is canceled), and finally attacks (faster Pokémon attacks first; if a defender faints, it cannot counterattack).
- **End of Game:** The match ends when one player has no Pokémon with `currentHP > 0`. The winner and full round-by-round battle history are printed before dynamic memory is freed.