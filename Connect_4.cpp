#include <iostream>
#include <thread>
#include <chrono>
#include <string>

using namespace std;

// Helper function to draw the fully framed game screen with team-colored flying coins on win
void drawGame(const int board[][7], int animRow, int col, int player, const string& currentMsg, int confettiPhase = 0, int winningPlayer = 0) {
    cout << "\033[2J\033[H"; // Clear screen
    
    // Choose coin color based on winning player (Red for 1, Yellow for 2)
    string coinColor = "\033[37m"; // Default white/gray
    if (winningPlayer == 1) coinColor = "\033[31m";
    else if (winningPlayer == 2) coinColor = "\033[33m";

    // Outer Frame Top
    cout << "============================================" << endl;

    // Confetti Row 1 (Flying coins in the side spaces)
    if (confettiPhase == 1) {
        cout << "|  " << coinColor << "0" << "\033[0m   " << "      \033[36m*WINNER*\033[0m      " << "     " << coinColor << "0" << "\033[0m  |" << endl;
    } else if (confettiPhase == 2) {
        cout << "|      " << coinColor << "0" << "\033[0m   " << "                 " << "   " << coinColor << "0" << "\033[0m      |" << endl;
    } else {
        cout << "|                                          |" << endl;
    }

    // Message Box Header (Width 38, Framed inside)
    cout << "|    __________________________________    |" << endl;
    cout << "|   |                                  |   |" << endl;
    
    // Print formatted message box contents
    cout << "|   |  ";
    if (currentMsg == "P1_TURN") {
        cout << "Player 1's turn (\033[31mRed\033[0m)         ";
    } else if (currentMsg == "P2_TURN") {
        cout << "Player 2's turn (\033[33mYellow\033[0m)      ";
    } else if (currentMsg == "RED_DROP") {
        cout << "\033[31mRed dropping...\033[0m                  ";
    } else if (currentMsg == "YELLOW_DROP") {
        cout << "\033[33mYellow dropping...\033[0m               ";
    } else if (currentMsg == "P1_WIN") {
        cout << "\033[31mPlayer 1 (Red) Wins!\033[0m             ";
    } else if (currentMsg == "P2_WIN") {
        cout << "\033[33mPlayer 2 (Yellow) Wins!\033[0m          ";
    } else {
        string padded = currentMsg;
        if (padded.length() < 34) padded += string(34 - padded.length(), ' ');
        cout << padded.substr(0, 34);
    }
    cout << "  |   |" << endl;

    cout << "|   |                                  |   |" << endl;
    cout << "|    ----------------------------------    |" << endl;

    // Confetti Row 2 (Flying coins in side spaces)
    if (confettiPhase == 1) {
        cout << "|      " << coinColor << "0" << "\033[0m   " << "                             " << coinColor << "0" << "\033[0m      |" << endl;
    } else if (confettiPhase == 2) {
        cout << "|  " << coinColor << "0" << "\033[0m        " << "                             " << "   " << coinColor << "0" << "\033[0m  |" << endl;
    } else {
        cout << "|                                          |" << endl;
    }

    string indent = "            "; 

    // Border top "slots"
    cout << indent << "| _|_|_|_|_|_|_|_|" << endl;
    cout << indent << "| " << endl;

    for (int i = 5; i >= 0; i--) {
        cout << indent << "| "; 
        for (int j = 0; j < 7; j++) {
            if (i == animRow && j == col) {
                if (player == 1) cout << "\033[31m" << 0 << "\033[0m ";
                else cout << "\033[33m" << 0 << "\033[0m ";
            } 
            else if (board[i][j] == 0) {
                cout << board[i][j] << " ";
            }
            else if (board[i][j] == 1) {
                cout << "\033[31m" << 0 << "\033[0m ";
            }
            else if (board[i][j] == 2) {
                cout << "\033[33m" << 0 << "\033[0m ";
            }
        }
        cout << "|" << endl;
    }
    cout << indent << "| ________________" << endl;

    // Outer Frame (bototm)
    cout << "============================================" << endl;
}

// Drop animation
void insertANIMATION(int col, int targetRow, int player, const int board[][7], const string& msg)
{
    for (int i = 5; i >= targetRow; i--)
    {
        drawGame(board, i, col, player, msg, 0, 0);
        this_thread::sleep_for(chrono::milliseconds(75));
    }
}

// Celebration
void triggerWinCelebration(const int board[][7], int winningPlayer) {
    string winKey = (winningPlayer == 1) ? "P1_WIN" : "P2_WIN";
    string emptyKey = "                          "; 

    for (int i = 0; i < 6; i++) {
        drawGame(board, -1, -1, 0, winKey, 1, winningPlayer);
        this_thread::sleep_for(chrono::milliseconds(300));

        drawGame(board, -1, -1, 0, emptyKey, 2, winningPlayer);
        this_thread::sleep_for(chrono::milliseconds(300));
    }

    drawGame(board, -1, -1, 0, winKey, 1, winningPlayer);
}

// Win check
bool checkWin(const int board[][7], int player)
{
    // Check horizontal
    for (int r = 0; r < 6; r++) {
        for (int c = 0; c < 4; c++) {
            if (board[r][c] == player && board[r][c+1] == player && 
                board[r][c+2] == player && board[r][c+3] == player)
                return true;
        }
    }
    // Check vertical
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 7; c++) {
            if (board[r][c] == player && board[r+1][c] == player && 
                board[r+2][c] == player && board[r+3][c] == player)
                return true;
        }
    }
    // Check diagonal (positive slope)
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 4; c++) {
            if (board[r][c] == player && board[r+1][c+1] == player && 
                board[r+2][c+2] == player && board[r+3][c+3] == player)
                return true;
        }
    }
    // Check diagonal (negative slope)
    for (int r = 3; r < 6; r++) {
        for (int c = 0; c < 4; c++) {
            if (board[r][c] == player && board[r-1][c+1] == player && 
                board[r-2][c+2] == player && board[r-3][c+3] == player)
                return true;
        }
    }
    return false;
}

void connect4()
{
    int board[6][7];
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 7; j++) {
            board[i][j] = 0;
        }
    }
    
    int turn = 1; 
    int step = 0;
    string msg = "P1_TURN";
    
    // Main game 
    while (step < 42) // Total 42 squares
    {
        int x, y = -1;
        
        drawGame(board, -1, -1, turn, msg, 0, 0);
        
        if (turn == 1) cout << "\nPlayer 1 (Red), choose column (1-7): ";
        else cout << "\nPlayer 2 (Yellow), choose column (1-7): ";
        
        cin >> x;
        
        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            msg = "Invalid input! Use numbers 1-7.";
            continue;
        }
        
        x = x - 1;
        
        if (x < 0 || x > 6) {
            msg = "Out of bounds! Choose 1 to 7.";
            continue;
        }

        for (int i = 0; i < 6; i++) {
            if (board[i][x] == 0) {
                y = i;
                break; 
            }
        }
        
        if (y == -1) {
            msg = "That column is full! Try another.";
            continue;
        }

        msg = (turn == 1) ? "RED_DROP" : "YELLOW_DROP";
        insertANIMATION(x, y, turn, board, msg);

        board[y][x] = turn;

        // Check win 
        if (checkWin(board, turn)) {
            triggerWinCelebration(board, turn);
            cout << "\n\n=== GAME OVER! ===\n" << endl;
            return; 
        }

        step++;

        if (turn == 1) {
            turn = 2;
            msg = "P2_TURN";
        } else {
            turn = 1;
            msg = "P1_TURN";
        }
    }
    
    drawGame(board, -1, -1, 0, "It's a Draw!", 0, 0);
    cout << "\n\n=== GAME OVER: It's a Draw! ===\n" << endl;
}

int main()
{
    connect4();
    return 0;
}
