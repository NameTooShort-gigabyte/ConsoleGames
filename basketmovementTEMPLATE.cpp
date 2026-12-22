#include <iostream>
#include <chrono>
#include <thread>
#include <string>
#include <algorithm>
#include <unistd.h>
#include <termios.h>
#include <sys/select.h>

using namespace std;

class EggCatchingGame {
public:
    enum {
        WIDTH = 40,
        HEIGHT = 20,
        MIN_BASKET_WIDTH = 4,
        MAX_BASKET_WIDTH = 14
    };

    struct Point {
        int x, y;
    };

private:
    int basketWidth;
    Point basket;
    Point prevBasket;
    int prevBasketWidth;
    int basketSpeed;

    int score;
    int prevScore;
    int lives;
    int prevLives;

    bool gameOver;

    struct termios org_opts, new_opts;

    bool hasInput() {
        struct timeval tv = {0L, 0L};
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);
        return select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv) > 0;
    }

    bool readByte(char& out) {
        ssize_t n = read(STDIN_FILENO, &out, 1);
        return n == 1;
    }

public:
    EggCatchingGame() {
        basketWidth = 6;
        basket = { WIDTH / 2 - 3, HEIGHT - 2 };
        prevBasket = basket;
        prevBasketWidth = basketWidth;
        basketSpeed = 1;

        score = 0;
        prevScore = -1;
        lives = 3;
        prevLives = -1;

        gameOver = false;
    }

    void initTerminal() {
        tcgetattr(STDIN_FILENO, &org_opts);
        new_opts = org_opts;
        new_opts.c_lflag &= ~(ICANON | ECHO | IXON);
        new_opts.c_iflag &= ~(IXON | ICRNL);
        new_opts.c_cc[VMIN] = 0;
        new_opts.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &new_opts);
    }

    void restoreTerminal() {
        tcsetattr(STDIN_FILENO, TCSANOW, &org_opts);
    }

    void drawBoard() {
        string out;
        out.reserve(WIDTH * HEIGHT * 2);
        out += "\033[2J\033[H\033[?25l";
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                if (y == 0 || x == 0 || x == WIDTH - 1) {
                    out += '#';
                } else {
                    out += ' ';
                }
            }
            out += '\n';
        }
        cout << out << flush;
    }

    void run() {
        initTerminal();
        drawBoard();

        using clock = chrono::steady_clock;
        const auto frameDuration = chrono::milliseconds(16);
        const auto holdGrace = chrono::milliseconds(160);
        const auto stepInterval = chrono::milliseconds(45);

        auto nextFrame = clock::now();
        auto lastKeyTime = clock::steady_clock::time_point{};
        auto lastStepTime = clock::steady_clock::time_point{};
        int heldDir = 0;

        while (!gameOver) {
            auto now = clock::now();
            prevBasket = basket;
            prevBasketWidth = basketWidth;

            // Drain buffered keys; keep the latest direction
            int reads = 0;
            while (reads < 64 && hasInput()) {
                char key = 0;
                if (!readByte(key)) break;
                reads++;

                if (key == 'a' || key == 'A') {
                    heldDir = -1;
                    lastKeyTime = now;
                } else if (key == 'd' || key == 'D') {
                    heldDir = 1;
                    lastKeyTime = now;
                } else if (key == 27 || key == 'q' || key == 'Q') {
                    gameOver = true;
                }
            }

            // Release held direction only after grace window expires
            if (heldDir != 0 && (now - lastKeyTime) > holdGrace) {
                heldDir = 0;
            }

            // Step at a steady rate instead of every 16ms frame
            if (heldDir != 0 && (now - lastStepTime) >= stepInterval) {
                basket.x += heldDir * basketSpeed;
                basket.x = max(1, min(WIDTH - 1 - basketWidth, basket.x));
                lastStepTime = now;
            }

            string frameOut;

            if (score != prevScore || lives != prevLives) {
                frameOut += "\033[1;1H\033[2KScore: " + to_string(score) +
                            "  |  Lives: " + string(max<int>(0, lives), 'O');
                prevScore = score;
                prevLives = lives;
            }

            if (basket.x != prevBasket.x || basketWidth != prevBasketWidth) {
                frameOut += "\033[" + to_string(prevBasket.y + 2) + ";" +
                            to_string(prevBasket.x + 1) + "H" +
                            string(prevBasketWidth, ' ');

                frameOut += "\033[" + to_string(basket.y + 2) + ";" +
                            to_string(basket.x + 1) + "H|" +
                            string(basketWidth - 2, '=') + "|";
            }

            if (!frameOut.empty()) {
                cout << frameOut << flush;
            }

            nextFrame += frameDuration;
            now = clock::now();
            if (nextFrame > now) {
                this_thread::sleep_until(nextFrame);
            } else {
                nextFrame = now;
            }
        }

        restoreTerminal();
        cout << "\033[?25h\033[" << (HEIGHT + 3) << ";1H\n";
        cout << "GAME OVER! Final Score: " << score << "\n";
    }
};

int main() {
    EggCatchingGame game;
    game.run();
    return 0;
}
