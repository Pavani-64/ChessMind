# Chess Game in C++

A fully functional chess game implemented in C++ with all standard chess rules and features.

## Features

- **Complete Chess Rules**: All standard chess piece movements and rules
- **Special Moves**: Castling, en passant, pawn promotion
- **Game State Detection**: Check, checkmate, and stalemate detection
- **Move Validation**: Comprehensive move validation preventing illegal moves
- **Console Interface**: Clean, easy-to-use text-based interface
- **No External Dependencies**: Pure C++ implementation

## Compilation

### Using Makefile (Recommended)
```bash
make
```

### Manual Compilation
```bash
g++ -std=c++11 -Wall -Wextra -O2 -o chess chess.cpp
```

## Running the Game

```bash
./chess
```

Or use the makefile:
```bash
make run
```

## How to Play

1. **Move Format**: Enter moves in the format `e2 e4` (from square to square)
2. **Coordinates**: 
   - Files (columns): a, b, c, d, e, f, g, h
   - Ranks (rows): 1, 2, 3, 4, 5, 6, 7, 8
3. **Piece Symbols**:
   - Uppercase letters: White pieces
   - Lowercase letters: Black pieces
   - P/p: Pawn, R/r: Rook, N/n: Knight, B/b: Bishop, Q/q: Queen, K/k: King
   - Dots (.) represent empty squares

## Game Rules

- **Pawns**: Move forward one square, or two squares on first move. Capture diagonally.
- **Rooks**: Move horizontally and vertically any number of squares.
- **Knights**: Move in L-shape (2 squares in one direction, 1 square perpendicular).
- **Bishops**: Move diagonally any number of squares.
- **Queens**: Combine rook and bishop movements.
- **Kings**: Move one square in any direction.
- **Castling**: King moves two squares toward rook, rook moves to other side of king.
- **En Passant**: Special pawn capture when opponent pawn moves two squares.
- **Pawn Promotion**: Pawns become queens when reaching the opposite end.

## Game End Conditions

- **Checkmate**: King is in check with no legal moves available
- **Stalemate**: Player has no legal moves but is not in check
- **Check**: King is under attack (player must move to escape)

## Controls

- Enter moves as `e2 e4`
- Type `quit` to exit the game

## Example Game

```
Welcome to Chess!
Enter moves in format: e2 e4 (from square to square)
Type 'quit' to exit

  a b c d e f g h
  ---------------
8 r n b q k b n r 8
7 p p p p p p p p 7
6 . . . . . . . . 6
5 . . . . . . . . 5
4 . . . . . . . . 4
3 . . . . . . . . 3
2 P P P P P P P P 2
1 R N B Q K B N R 1
  ---------------
  a b c d e f g h
Current player: White

Enter move: e2 e4
```

## Technical Details

- **Language**: C++11
- **Compiler**: GCC/G++ compatible
- **Platform**: Cross-platform (Windows, Linux, macOS)
- **Memory**: Minimal memory footprint
- **Performance**: Optimized for real-time gameplay

## Building from Source

The game requires a C++11 compatible compiler. Tested with:
- GCC 4.8+
- Clang 3.3+
- MSVC 2013+

## License

This is a free educational project. Feel free to use, modify, and distribute.
