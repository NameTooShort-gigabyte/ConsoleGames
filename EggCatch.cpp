#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <unistd.h>   
#include <termios.h>  
#include <sys/select.h> 
#include <cstdlib>
#include <ctime>
#include <cmath> 

using namespace std;

const int WIDTH = 40;
const int HEIGHT = 20;

struct Point { int x, y; };

int kbhit() {
    struct timeval tv = {0L, 0L};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(0, &fds);
    return select(1, &fds, NULL, NULL, &tv);
}

char getch() {
    char buf = 0;
    if (read(0, &buf, 1) < 0) {
        perror("read()");
    }
    return buf;
}

void moveCursor(int x, int y) {
    cout << "\033[" << (y + 2) << ";" << (x + 1) << "H";
}

int main() {
    srand(time(0));

    int basketWidth = 6;
    Point basket = { WIDTH / 2 - 3, HEIGHT - 2 };
    Point prevBasket = basket;
    int prevBasketWidth = basketWidth;
    int basketSpeed = 3;
    
    int score = 0; 
    int prevScore = -1;
    int lives = 3;
    int prevLives = -1;

    struct Egg {
        float x, y;
        float baseSpeed; 
        float speed;
        bool isSpecial;
        bool isBlue;
    };

    // Function to calculate speed multiplier based on updated score milestones (starts at 300)
    auto getSpeedMultiplier = [](int currentScore) {
        if (currentScore < 300) return 1.0f;
        if (currentScore < 1000) return 1.5f; // First 1.5x tier triggered at 300 score
        
        // For 1,000 and above, calculate tiers (1k = tier 2, 10k = tier 3, etc.)
        int tier = (int)log10(currentScore) - 2; 
        return (float)pow(1.5, tier + 1);
    };

    // Pass score by reference so spawnEgg always reads the live score
    auto spawnEgg = [&getSpeedMultiplier, &score]() {
        Egg e;
        e.x = (float)(rand() % (WIDTH - 4) + 2);
        e.y = 1.0f;
        
        float baseStartSpeed = 0.15f;
        e.baseSpeed = baseStartSpeed * getSpeedMultiplier(score);
        e.speed = e.baseSpeed;
        
        int chance = rand() % 100; // 0 to 99
        if (chance == 0) {
            e.isBlue = true;     // 1 in 100 chance for Blue Egg
            e.isSpecial = false;
        } else if (chance < 10) {
            e.isBlue = false;
            e.isSpecial = true;  // 10% chance for Red Egg
        } else {
            e.isBlue = false;
            e.isSpecial = false; // Normal egg
        }
        return e;
    };

    Egg egg = spawnEgg();
    Point prevEgg = {(int)egg.x, (int)egg.y};

    bool gameOver = false;

    struct termios org_opts, new_opts;
    tcgetattr(STDIN_FILENO, &org_opts);
    new_opts = org_opts;
    new_opts.c_lflag &= ~(ICANON | ECHO);
    new_opts.c_cc[VMIN] = 1;
    new_opts.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &new_opts);

    // Initial frame board construction
    cout << "\033[2J\033[H"; 
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            if (y == 0 || x == 0 || x == WIDTH - 1) {
                cout << "#";
            } else {
                cout << " ";
            }
        }
        cout << "\n";
    }

    while (!gameOver) {
        prevBasket = basket;
        prevBasketWidth = basketWidth;
        prevEgg = {(int)egg.x, (int)egg.y};

        // --- INPUT HANDLING ---
        while (kbhit()) {
            char key = getch();
            if (key == 'a' || key == 'A') {
                basket.x -= basketSpeed;
                if (basket.x < 1) basket.x = 1; 
            }
            if (key == 'd' || key == 'D') {
                basket.x += basketSpeed;
                if (basket.x + basketWidth > WIDTH - 1) {
                    basket.x = WIDTH - 1 - basketWidth;
                }
            }
            if (key == 27) { 
                gameOver = true;
            }
        }

        // --- ACCELERATING EGG PHYSICS ---
        egg.y += egg.speed;
        egg.speed += 0.01f;

        int intEggX = (int)egg.x;
        int intEggY = (int)egg.y;
        int prevIntEggX = (int)prevEgg.x;
        int prevIntEggY = (int)prevEgg.y;

        // Check if egg reached the basket line
        if (intEggY == basket.y) {
            if (intEggX >= basket.x && intEggX < basket.x + basketWidth) {
                if (egg.isBlue) {
                    score += 100;
                    basketWidth += 2; // Make basket bigger
                    if (basketWidth > 14) basketWidth = 14; 
                    if (basket.x + basketWidth > WIDTH - 1) {
                        basket.x = WIDTH - 1 - basketWidth;
                    }
                } else if (egg.isSpecial) {
                    score += 50;
                    lives++;
                } else {
                    score += 10;
                }
                moveCursor(intEggX, intEggY);
                cout << " "; // Clean up catch spot
                egg = spawnEgg();
                prevEgg = {(int)egg.x, (int)egg.y};
            }
        }

        // Check if egg hit the floor (missed!)
        if (intEggY >= HEIGHT - 1) {
            if (!egg.isSpecial && !egg.isBlue) {
                lives--;
            }
            if (lives <= 0) {
                gameOver = true;
            } else {
                moveCursor(prevIntEggX, prevIntEggY);
                cout << " ";
                egg = spawnEgg();
                prevEgg = {(int)egg.x, (int)egg.y};
                intEggX = (int)egg.x;
                intEggY = (int)egg.y;
            }
        }

        // --- SMART RENDERING ---
        if (score != prevScore || lives != prevLives) {
            cout << "\033[1;1HScore: " << score << "  |  Lives: " << string(lives, 'O') << "   ";
            prevScore = score;
            prevLives = lives;
        }

        // Draw Basket
        if (basket.x != prevBasket.x || basketWidth != prevBasketWidth) {
            moveCursor(prevBasket.x, prevBasket.y);
            cout << string(prevBasketWidth, ' ') << flush; 
        }
        moveCursor(basket.x, basket.y);
        
        string basketStr = "|" + string(basketWidth - 2, '=') + "|";
        cout << basketStr;

        // Draw Egg
        if (intEggX != prevIntEggX || intEggY != prevIntEggY) {
            moveCursor(prevIntEggX, prevIntEggY);
            cout << " "; 
        }
        moveCursor(intEggX, intEggY);
        if (egg.isBlue) {
            cout << "\033[34mO\033[0m"; // Blue 'O'
        } else if (egg.isSpecial) {
            cout << "\033[31mO\033[0m"; // Red 'O'
        } else {
            cout << "O"; // Normal white 'O'
        }

        cout << flush;
        
        this_thread::sleep_for(chrono::milliseconds(50));
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &org_opts);
    
    cout << "\033[" << (HEIGHT + 3) << ";1H\n";
    cout << "GAME OUT OF LIVES! Final Score: " << score << "\n";
    return 0;
}
