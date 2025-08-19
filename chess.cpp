#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cctype>

using namespace std;

// Chess piece types
enum class PieceType {
    EMPTY,
    PAWN,
    ROOK,
    KNIGHT,
    BISHOP,
    QUEEN,
    KING
};

// Colors
enum class Color {
    WHITE,
    BLACK
};

// Chess piece structure
struct Piece {
    PieceType type;
    Color color;
    bool hasMoved;
    
    Piece() : type(PieceType::EMPTY), color(Color::WHITE), hasMoved(false) {}
    Piece(PieceType t, Color c) : type(t), color(c), hasMoved(false) {}
};

// Position structure
struct Position {
    int row, col;
    
    Position(int r = 0, int c = 0) : row(r), col(c) {}
    
    bool isValid() const {
        return row >= 0 && row < 8 && col >= 0 && col < 8;
    }
    
    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }
};

// Move structure
struct Move {
    Position from, to;
    PieceType promotion;
    bool isEnPassant;
    bool isCastling;
    
    Move(Position f, Position t) : from(f), to(t), promotion(PieceType::EMPTY), 
                                   isEnPassant(false), isCastling(false) {}
};

// Chess game class
class ChessGame {
private:
    Piece board[8][8];
    Color currentPlayer;
    bool whiteKingMoved, blackKingMoved;
    bool whiteRookLeftMoved, whiteRookRightMoved;
    bool blackRookLeftMoved, blackRookRightMoved;
    Position enPassantTarget;
    vector<Move> moveHistory;
    
public:
    ChessGame() {
        initializeBoard();
        currentPlayer = Color::WHITE;
        whiteKingMoved = blackKingMoved = false;
        whiteRookLeftMoved = whiteRookRightMoved = false;
        blackRookLeftMoved = blackRookRightMoved = false;
        enPassantTarget = Position(-1, -1);
    }
    
    void initializeBoard() {
        // Initialize empty board
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                board[i][j] = Piece();
            }
        }
        
        // Set up pawns
        for (int j = 0; j < 8; j++) {
            board[1][j] = Piece(PieceType::PAWN, Color::BLACK);
            board[6][j] = Piece(PieceType::PAWN, Color::WHITE);
        }
        
        // Set up other pieces
        board[0][0] = board[0][7] = Piece(PieceType::ROOK, Color::BLACK);
        board[0][1] = board[0][6] = Piece(PieceType::KNIGHT, Color::BLACK);
        board[0][2] = board[0][5] = Piece(PieceType::BISHOP, Color::BLACK);
        board[0][3] = Piece(PieceType::QUEEN, Color::BLACK);
        board[0][4] = Piece(PieceType::KING, Color::BLACK);
        
        board[7][0] = board[7][7] = Piece(PieceType::ROOK, Color::WHITE);
        board[7][1] = board[7][6] = Piece(PieceType::KNIGHT, Color::WHITE);
        board[7][2] = board[7][5] = Piece(PieceType::BISHOP, Color::WHITE);
        board[7][3] = Piece(PieceType::QUEEN, Color::WHITE);
        board[7][4] = Piece(PieceType::KING, Color::WHITE);
    }
    
    void printBoard() const {
        cout << "  a b c d e f g h\n";
        cout << "  ---------------\n";
        for (int i = 0; i < 8; i++) {
            cout << 8 - i << " ";
            for (int j = 0; j < 8; j++) {
                cout << getPieceSymbol(board[i][j]) << " ";
            }
            cout << 8 - i << "\n";
        }
        cout << "  ---------------\n";
        cout << "  a b c d e f g h\n";
        cout << "Current player: " << (currentPlayer == Color::WHITE ? "White" : "Black") << "\n\n";
    }
    
    char getPieceSymbol(const Piece& piece) const {
        if (piece.type == PieceType::EMPTY) return '.';
        
        char symbol;
        switch (piece.type) {
            case PieceType::PAWN: symbol = 'P'; break;
            case PieceType::ROOK: symbol = 'R'; break;
            case PieceType::KNIGHT: symbol = 'N'; break;
            case PieceType::BISHOP: symbol = 'B'; break;
            case PieceType::QUEEN: symbol = 'Q'; break;
            case PieceType::KING: symbol = 'K'; break;
            default: symbol = '?';
        }
        
        return piece.color == Color::WHITE ? symbol : tolower(symbol);
    }
    
    bool isValidMove(const Move& move) const {
        if (!move.from.isValid() || !move.to.isValid()) return false;
        
        const Piece& fromPiece = board[move.from.row][move.from.col];
        const Piece& toPiece = board[move.to.row][move.to.col];
        
        // Check if source has a piece
        if (fromPiece.type == PieceType::EMPTY) return false;
        
        // Check if it's the player's turn
        if (fromPiece.color != currentPlayer) return false;
        
        // Check if destination has own piece
        if (toPiece.type != PieceType::EMPTY && toPiece.color == fromPiece.color) return false;
        
        // Check piece-specific movement rules
        if (!isValidPieceMove(move)) return false;
        
        // Check if move would put own king in check
        return !wouldMoveExposeKing(move);
    }
    
    bool isValidPieceMove(const Move& move) const {
        const Piece& piece = board[move.from.row][move.from.col];
        
        switch (piece.type) {
            case PieceType::PAWN:
                return isValidPawnMove(move);
            case PieceType::ROOK:
                return isValidRookMove(move);
            case PieceType::KNIGHT:
                return isValidKnightMove(move);
            case PieceType::BISHOP:
                return isValidBishopMove(move);
            case PieceType::QUEEN:
                return isValidQueenMove(move);
            case PieceType::KING:
                return isValidKingMove(move);
            default:
                return false;
        }
    }
    
    bool isValidPawnMove(const Move& move) const {
        const Piece& piece = board[move.from.row][move.from.col];
        int rowDiff = move.to.row - move.from.row;
        int colDiff = move.to.col - move.from.col;
        int direction = (piece.color == Color::WHITE) ? -1 : 1;
        
        // Forward move
        if (colDiff == 0) {
            if (rowDiff == direction) {
                return board[move.to.row][move.to.col].type == PieceType::EMPTY;
            }
            if (rowDiff == 2 * direction && !piece.hasMoved) {
                int middleRow = move.from.row + direction;
                return board[middleRow][move.from.col].type == PieceType::EMPTY &&
                       board[move.to.row][move.to.col].type == PieceType::EMPTY;
            }
        }
        
        // Capture move
        if (abs(colDiff) == 1 && rowDiff == direction) {
            if (board[move.to.row][move.to.col].type != PieceType::EMPTY) return true;
            
            // En passant
            if (move.to == enPassantTarget) return true;
        }
        
        return false;
    }
    
    bool isValidRookMove(const Move& move) const {
        int rowDiff = move.to.row - move.from.row;
        int colDiff = move.to.col - move.from.col;
        
        if (rowDiff != 0 && colDiff != 0) return false;
        
        int rowStep = (rowDiff == 0) ? 0 : (rowDiff > 0 ? 1 : -1);
        int colStep = (colDiff == 0) ? 0 : (colDiff > 0 ? 1 : -1);
        
        int currentRow = move.from.row + rowStep;
        int currentCol = move.from.col + colStep;
        
        while (currentRow != move.to.row || currentCol != move.to.col) {
            if (board[currentRow][currentCol].type != PieceType::EMPTY) return false;
            currentRow += rowStep;
            currentCol += colStep;
        }
        
        return true;
    }
    
    bool isValidKnightMove(const Move& move) const {
        int rowDiff = abs(move.to.row - move.from.row);
        int colDiff = abs(move.to.col - move.from.col);
        return (rowDiff == 2 && colDiff == 1) || (rowDiff == 1 && colDiff == 2);
    }
    
    bool isValidBishopMove(const Move& move) const {
        int rowDiff = move.to.row - move.from.row;
        int colDiff = move.to.col - move.from.col;
        
        if (abs(rowDiff) != abs(colDiff)) return false;
        
        int rowStep = (rowDiff > 0) ? 1 : -1;
        int colStep = (colDiff > 0) ? 1 : -1;
        
        int currentRow = move.from.row + rowStep;
        int currentCol = move.from.col + colStep;
        
        while (currentRow != move.to.row && currentCol != move.to.col) {
            if (board[currentRow][currentCol].type != PieceType::EMPTY) return false;
            currentRow += rowStep;
            currentCol += colStep;
        }
        
        return true;
    }
    
    bool isValidQueenMove(const Move& move) const {
        return isValidRookMove(move) || isValidBishopMove(move);
    }
    
    bool isValidKingMove(const Move& move) const {
        int rowDiff = abs(move.to.row - move.from.row);
        int colDiff = abs(move.to.col - move.from.col);
        
        // Normal king move
        if (rowDiff <= 1 && colDiff <= 1) return true;
        
        // Castling
        if (rowDiff == 0 && colDiff == 2) {
            return canCastle(move);
        }
        
        return false;
    }
    
    bool canCastle(const Move& move) const {
        const Piece& king = board[move.from.row][move.from.col];
        if (king.hasMoved) return false;
        
        bool isKingside = move.to.col > move.from.col;
        
        if (king.color == Color::WHITE) {
            if (isKingside && whiteRookRightMoved) return false;
            if (!isKingside && whiteRookLeftMoved) return false;
        } else {
            if (isKingside && blackRookRightMoved) return false;
            if (!isKingside && blackRookLeftMoved) return false;
        }
        
        // Check if squares between king and rook are empty
        int startCol = isKingside ? move.from.col + 1 : move.from.col - 1;
        int endCol = isKingside ? move.to.col : move.to.col + 1;
        
        for (int col = startCol; col < endCol; col++) {
            if (board[move.from.row][col].type != PieceType::EMPTY) return false;
        }
        
        // Check if king is in check or would pass through check
        if (isKingInCheck(king.color)) return false;
        
        // Check intermediate squares for check
        for (int col = startCol; col <= move.from.col + (isKingside ? 1 : -1); col++) {
            if (isSquareUnderAttack(Position(move.from.row, col), king.color)) return false;
        }
        
        return true;
    }
    
    bool isKingInCheck(Color color) const {
        Position kingPos = findKing(color);
        return isSquareUnderAttack(kingPos, color);
    }
    
    Position findKing(Color color) const {
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                if (board[i][j].type == PieceType::KING && board[i][j].color == color) {
                    return Position(i, j);
                }
            }
        }
        return Position(-1, -1);
    }
    
    Position findKingOnBoard(const Piece tempBoard[8][8], Color color) const {
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                if (tempBoard[i][j].type == PieceType::KING && tempBoard[i][j].color == color) {
                    return Position(i, j);
                }
            }
        }
        return Position(-1, -1);
    }
    
    bool isValidPieceMoveOnBoard(const Move& move, const Piece tempBoard[8][8]) const {
        const Piece& piece = tempBoard[move.from.row][move.from.col];
        
        switch (piece.type) {
            case PieceType::PAWN:
                return isValidPawnMoveOnBoard(move, tempBoard);
            case PieceType::ROOK:
                return isValidRookMoveOnBoard(move, tempBoard);
            case PieceType::KNIGHT:
                return isValidKnightMoveOnBoard(move, tempBoard);
            case PieceType::BISHOP:
                return isValidBishopMoveOnBoard(move, tempBoard);
            case PieceType::QUEEN:
                return isValidQueenMoveOnBoard(move, tempBoard);
            case PieceType::KING:
                return isValidKingMoveOnBoard(move, tempBoard);
            default:
                return false;
        }
    }
    
    bool isValidPawnMoveOnBoard(const Move& move, const Piece tempBoard[8][8]) const {
        const Piece& piece = tempBoard[move.from.row][move.from.col];
        int rowDiff = move.to.row - move.from.row;
        int colDiff = move.to.col - move.from.col;
        int direction = (piece.color == Color::WHITE) ? -1 : 1;
        
        // Forward move
        if (colDiff == 0) {
            if (rowDiff == direction) {
                return tempBoard[move.to.row][move.to.col].type == PieceType::EMPTY;
            }
            if (rowDiff == 2 * direction && !piece.hasMoved) {
                int middleRow = move.from.row + direction;
                return tempBoard[middleRow][move.from.col].type == PieceType::EMPTY &&
                       tempBoard[move.to.row][move.to.col].type == PieceType::EMPTY;
            }
        }
        
        // Capture move
        if (abs(colDiff) == 1 && rowDiff == direction) {
            return tempBoard[move.to.row][move.to.col].type != PieceType::EMPTY;
        }
        
        return false;
    }
    
    bool isValidRookMoveOnBoard(const Move& move, const Piece tempBoard[8][8]) const {
        int rowDiff = move.to.row - move.from.row;
        int colDiff = move.to.col - move.from.col;
        
        if (rowDiff != 0 && colDiff != 0) return false;
        
        int rowStep = (rowDiff == 0) ? 0 : (rowDiff > 0 ? 1 : -1);
        int colStep = (colDiff == 0) ? 0 : (colDiff > 0 ? 1 : -1);
        
        int currentRow = move.from.row + rowStep;
        int currentCol = move.from.col + colStep;
        
        while (currentRow != move.to.row || currentCol != move.to.col) {
            if (tempBoard[currentRow][currentCol].type != PieceType::EMPTY) return false;
            currentRow += rowStep;
            currentCol += colStep;
        }
        
        return true;
    }
    
    bool isValidKnightMoveOnBoard(const Move& move, const Piece tempBoard[8][8]) const {
        int rowDiff = abs(move.to.row - move.from.row);
        int colDiff = abs(move.to.col - move.from.col);
        return (rowDiff == 2 && colDiff == 1) || (rowDiff == 1 && colDiff == 2);
    }
    
    bool isValidBishopMoveOnBoard(const Move& move, const Piece tempBoard[8][8]) const {
        int rowDiff = move.to.row - move.from.row;
        int colDiff = move.to.col - move.from.col;
        
        if (abs(rowDiff) != abs(colDiff)) return false;
        
        int rowStep = (rowDiff > 0) ? 1 : -1;
        int colStep = (colDiff > 0) ? 1 : -1;
        
        int currentRow = move.from.row + rowStep;
        int currentCol = move.from.col + colStep;
        
        while (currentRow != move.to.row && currentCol != move.to.col) {
            if (tempBoard[currentRow][currentCol].type != PieceType::EMPTY) return false;
            currentRow += rowStep;
            currentCol += colStep;
        }
        
        return true;
    }
    
    bool isValidQueenMoveOnBoard(const Move& move, const Piece tempBoard[8][8]) const {
        return isValidRookMoveOnBoard(move, tempBoard) || isValidBishopMoveOnBoard(move, tempBoard);
    }
    
    bool isValidKingMoveOnBoard(const Move& move, const Piece tempBoard[8][8]) const {
        int rowDiff = abs(move.to.row - move.from.row);
        int colDiff = abs(move.to.col - move.from.col);
        return rowDiff <= 1 && colDiff <= 1;
    }
    
    bool isSquareUnderAttack(const Position& pos, Color defendingColor) const {
        Color attackingColor = (defendingColor == Color::WHITE) ? Color::BLACK : Color::WHITE;
        
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                if (board[i][j].type != PieceType::EMPTY && board[i][j].color == attackingColor) {
                    Move attackMove(Position(i, j), pos);
                    if (isValidPieceMove(attackMove)) return true;
                }
            }
        }
        return false;
    }
    
    bool wouldMoveExposeKing(const Move& move) const {
        // Create a copy of the board for testing
        Piece tempBoard[8][8];
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                tempBoard[i][j] = board[i][j];
            }
        }
        
        // Make temporary move on copy
        tempBoard[move.to.row][move.to.col] = tempBoard[move.from.row][move.from.col];
        tempBoard[move.from.row][move.from.col] = Piece();
        
        // Check if this would expose king (simplified check)
        Color defendingColor = currentPlayer;
        Position kingPos = findKingOnBoard(tempBoard, defendingColor);
        
        // Check if any opponent piece can attack the king
        Color attackingColor = (defendingColor == Color::WHITE) ? Color::BLACK : Color::WHITE;
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                if (tempBoard[i][j].type != PieceType::EMPTY && tempBoard[i][j].color == attackingColor) {
                    Move attackMove(Position(i, j), kingPos);
                    if (isValidPieceMoveOnBoard(attackMove, tempBoard)) return true;
                }
            }
        }
        
        return false;
    }
    
    void makeMove(const Move& move) {
        if (!isValidMove(move)) {
            cout << "Invalid move!\n";
            return;
        }
        
        Piece& fromPiece = board[move.from.row][move.from.col];
        Piece& toPiece = board[move.to.row][move.to.col];
        
        // Handle castling
        if (move.isCastling) {
            handleCastling(move);
        }
        // Handle en passant
        else if (move.isEnPassant) {
            handleEnPassant(move);
        }
        // Handle pawn promotion
        else if (fromPiece.type == PieceType::PAWN && 
                 ((fromPiece.color == Color::WHITE && move.to.row == 0) ||
                  (fromPiece.color == Color::BLACK && move.to.row == 7))) {
            handlePawnPromotion(move);
        }
        // Normal move
        else {
            toPiece = fromPiece;
            toPiece.hasMoved = true;
            fromPiece = Piece();
        }
        
        // Update castling flags
        updateCastlingFlags(move);
        
        // Update en passant target
        updateEnPassantTarget(move);
        
        // Switch players
        currentPlayer = (currentPlayer == Color::WHITE) ? Color::BLACK : Color::WHITE;
        
        // Add to move history
        moveHistory.push_back(move);
    }
    
    void handleCastling(const Move& move) {
        Piece& king = board[move.from.row][move.from.col];
        bool isKingside = move.to.col > move.from.col;
        
        // Move king
        board[move.to.row][move.to.col] = king;
        board[move.to.row][move.to.col].hasMoved = true;
        board[move.from.row][move.from.col] = Piece();
        
        // Move rook
        int rookCol = isKingside ? 7 : 0;
        int newRookCol = isKingside ? move.to.col - 1 : move.to.col + 1;
        board[move.to.row][newRookCol] = board[move.to.row][rookCol];
        board[move.to.row][newRookCol].hasMoved = true;
        board[move.to.row][rookCol] = Piece();
    }
    
    void handleEnPassant(const Move& move) {
        Piece& pawn = board[move.from.row][move.from.col];
        board[move.to.row][move.to.col] = pawn;
        board[move.to.row][move.to.col].hasMoved = true;
        board[move.from.row][move.from.col] = Piece();
        
        // Remove captured pawn
        board[move.from.row][move.to.col] = Piece();
    }
    
    void handlePawnPromotion(const Move& move) {
        Piece& pawn = board[move.from.row][move.from.col];
        board[move.to.row][move.to.col] = Piece(PieceType::QUEEN, pawn.color);
        board[move.to.row][move.to.col].hasMoved = true;
        board[move.from.row][move.from.col] = Piece();
    }
    
    void updateCastlingFlags(const Move& move) {
        Piece& movedPiece = board[move.to.row][move.to.col];
        
        if (movedPiece.type == PieceType::KING) {
            if (movedPiece.color == Color::WHITE) whiteKingMoved = true;
            else blackKingMoved = true;
        } else if (movedPiece.type == PieceType::ROOK) {
            if (movedPiece.color == Color::WHITE) {
                if (move.from.col == 0) whiteRookLeftMoved = true;
                else if (move.from.col == 7) whiteRookRightMoved = true;
            } else {
                if (move.from.col == 0) blackRookLeftMoved = true;
                else if (move.from.col == 7) blackRookRightMoved = true;
            }
        }
    }
    
    void updateEnPassantTarget(const Move& move) {
        Piece& movedPiece = board[move.to.row][move.to.col];
        
        if (movedPiece.type == PieceType::PAWN && 
            abs(move.to.row - move.from.row) == 2) {
            enPassantTarget = Position((move.from.row + move.to.row) / 2, move.from.col);
        } else {
            enPassantTarget = Position(-1, -1);
        }
    }
    
    bool isCheckmate(Color color) const {
        if (!isKingInCheck(color)) return false;
        
        // Try all possible moves for all pieces of this color
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                if (board[i][j].type != PieceType::EMPTY && board[i][j].color == color) {
                    for (int ti = 0; ti < 8; ti++) {
                        for (int tj = 0; tj < 8; tj++) {
                            Move testMove(Position(i, j), Position(ti, tj));
                            if (isValidMove(testMove)) return false;
                        }
                    }
                }
            }
        }
        return true;
    }
    
    bool isStalemate(Color color) const {
        if (isKingInCheck(color)) return false;
        
        // Check if any legal moves exist
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                if (board[i][j].type != PieceType::EMPTY && board[i][j].color == color) {
                    for (int ti = 0; ti < 8; ti++) {
                        for (int tj = 0; tj < 8; tj++) {
                            Move testMove(Position(i, j), Position(ti, tj));
                            if (isValidMove(testMove)) return false;
                        }
                    }
                }
            }
        }
        return true;
    }
    
    Position parsePosition(const string& input) const {
        if (input.length() != 2) return Position(-1, -1);
        
        char colChar = tolower(input[0]);
        char rowChar = input[1];
        
        if (colChar < 'a' || colChar > 'h' || rowChar < '1' || rowChar > '8') {
            return Position(-1, -1);
        }
        
        int col = colChar - 'a';
        int row = 8 - (rowChar - '0');
        
        return Position(row, col);
    }
    
    void play() {
        cout << "Welcome to Chess!\n";
        cout << "Enter moves in format: e2 e4 (from square to square)\n";
        cout << "Type 'quit' to exit\n\n";
        
        while (true) {
            printBoard();
            
            if (isCheckmate(currentPlayer)) {
                cout << (currentPlayer == Color::WHITE ? "Black" : "White") << " wins by checkmate!\n";
                break;
            }
            
            if (isStalemate(currentPlayer)) {
                cout << "Game is a draw by stalemate!\n";
                break;
            }
            
            if (isKingInCheck(currentPlayer)) {
                cout << (currentPlayer == Color::WHITE ? "White" : "Black") << " is in check!\n";
            }
            
            cout << "Enter move: ";
            string input;
            getline(cin, input);
            
            if (input == "quit") break;
            
            size_t spacePos = input.find(' ');
            if (spacePos == string::npos) {
                cout << "Invalid format. Use: e2 e4\n";
                continue;
            }
            
            string fromStr = input.substr(0, spacePos);
            string toStr = input.substr(spacePos + 1);
            
            Position from = parsePosition(fromStr);
            Position to = parsePosition(toStr);
            
            if (!from.isValid() || !to.isValid()) {
                cout << "Invalid position format. Use: e2 e4\n";
                continue;
            }
            
            Move move(from, to);
            makeMove(move);
        }
        
        cout << "Thanks for playing!\n";
    }
};

int main() {
    ChessGame game;
    game.play();
    return 0;
}