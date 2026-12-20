#include <iostream>
#include <chrono>
#include <thread>
#include <string>
#include <vector>
#include <algorithm>
#include <unistd.h>
#include <termios.h>
#include <sys/select.h>
#include <cstdlib>
#include <ctime>
#include <cmath>

using namespace std;

class EggCatchingGame {
public:
    enum {
        WIDTH = 40,
        HEIGHT = 20,
        MAX_ACTIVE_EGGS = 2,
        MIN_BASKET_WIDTH = 4,
        MAX_BASKET_WIDTH = 14
    };

    struct Point {
        int x, y;
    };

    struct Egg {
        float x, y;
        int prevX, prevY;
        bool hasPrev;
        float baseSpeed;
        float speed;
        bool isSpecial;
        bool isBlue;
        bool isYellow;
        float driftX;
        float minHomingSpeed;
        float maxHomingSpeed;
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

    vector<Egg> eggs;
    int spawnCooldown;
    int swarmCooldown;
    int swarmTicksRemaining;
    int swarmYellowBudget;
    vector<int> swarmRedDropTicks;
    vector<int> swarmBlueDropTicks;
    bool prevSwarmActive;

    bool gameOver;

    struct termios org_opts, new_opts;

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

    float getSpeedMultiplier(int currentScore) {
        if (currentScore < 300) return 1.0f;
        if (currentScore < 1000) return 1.5f;

        int tier = (int)log10((double)currentScore) - 2;
        if (tier < 0) tier = 0;
        return (float)pow(1.5, tier + 1);
    }

    int rollSwarmYellowCount() {
        if ((rand() % 100) == 0) {
            int extra = 3 + (rand() % 3);
            return min<int>(MAX_ACTIVE_EGGS, extra);
        }
        if ((rand() % 20) == 0) {
            return min<int>(MAX_ACTIVE_EGGS, 2);
        }
        if ((rand() % 10) == 0) {
            return min<int>(MAX_ACTIVE_EGGS, 1);
        }
        return 0;
    }

    void scheduleSwarmSpecialDrops(int durationTicks) {
        swarmRedDropTicks.clear();
        swarmBlueDropTicks.clear();

        if (durationTicks <= 1) return;

        // 2 red eggs at random times during the swarm
        swarmRedDropTicks.push_back(1 + (rand() % (durationTicks - 1)));
        swarmRedDropTicks.push_back(1 + (rand() % (durationTicks - 1)));

        // 1 blue egg at a random time during the swarm
        swarmBlueDropTicks.push_back(1 + (rand() % (durationTicks - 1)));
    }

    bool consumeScheduledDrop(vector<int>& ticks, int currentTick) {
        for (size_t i = 0; i < ticks.size(); i++) {
            if (ticks[i] >= currentTick) {
                ticks.erase(ticks.begin() + i);
                return true;
            }
        }
        return false;
    }

    Egg makeEgg(float startY = 1.0f, bool allowYellow = true, int forcedType = 0) {
        // forcedType: 0 = normal/random, 1 = red special, 2 = blue
        Egg e;
        e.x = (float)(rand() % (WIDTH - 4) + 2);
        e.y = startY;
        e.prevX = (int)e.x;
        e.prevY = (int)e.y;
        e.hasPrev = false;

        float baseStartSpeed = 0.15f;
        e.baseSpeed = baseStartSpeed * getSpeedMultiplier(score);
        e.speed = e.baseSpeed;

        e.isBlue = false;
        e.isSpecial = false;
        e.isYellow = false;

        if (forcedType == 2) {
            e.isBlue = true;
        } else if (forcedType == 1) {
            e.isSpecial = true;
        } else if (!allowYellow) {
            if (swarmYellowBudget > 0) {
                e.isYellow = true;
                swarmYellowBudget--;
            }
        } else {
            int chance = rand() % 100;
            if (chance == 0) {
                e.isBlue = true;
            } else if (chance < 10) {
                e.isSpecial = true;
            } else if (chance < 20) {
                e.isYellow = true;
            }
        }

        int dirRoll = rand() % 3;
        if (dirRoll == 0) {
            e.driftX = -0.09f;
        } else if (dirRoll == 1) {
            e.driftX = 0.09f;
        } else {
            e.driftX = 0.0f;
        }

        e.minHomingSpeed = 0.08f;
        e.maxHomingSpeed = 1.35f;

        return e;
    }

    void trySpawnEgg(int maxEggsNow, int forcedType = 0) {
        if ((int)eggs.size() >= maxEggsNow) return;
        bool inSwarm = (swarmTicksRemaining > 0);
        eggs.push_back(makeEgg(1.0f, !inSwarm, forcedType));
    }

public:
    EggCatchingGame() {
        basketWidth = 6;
        basket = { WIDTH / 2 - 3, HEIGHT - 2 };
        prevBasket = basket;
        prevBasketWidth = basketWidth;
        basketSpeed = 3;

        score = 0;
        prevScore = -1;
        lives = 3;
        prevLives = -1;

        spawnCooldown = 0;
        swarmCooldown = 0;
        swarmTicksRemaining = 0;
        swarmYellowBudget = 0;
        prevSwarmActive = false;

        gameOver = false;
        eggs.push_back(makeEgg(1.0f, true, 0));
    }

    void initTerminal() {
        tcgetattr(STDIN_FILENO, &org_opts);
        new_opts = org_opts;
        new_opts.c_lflag &= ~(ICANON | ECHO);
        new_opts.c_cc[VMIN] = 1;
        new_opts.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &new_opts);
    }

    void restoreTerminal() {
        tcsetattr(STDIN_FILENO, TCSANOW, &org_opts);
    }

    void drawBoard() {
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
    }

    void clearEggCell(int x, int y) {
        if (x >= 1 && x < WIDTH - 1 && y >= 1 && y < HEIGHT - 1) {
            moveCursor(x, y);
            cout << " ";
        }
    }

    void run() {
        initTerminal();
        drawBoard();

        while (!gameOver) {
            prevBasket = basket;
            prevBasketWidth = basketWidth;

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

            int maxEggsNow = (swarmTicksRemaining > 0) ? MAX_ACTIVE_EGGS : 1;

            if (swarmTicksRemaining > 0) {
                swarmTicksRemaining--;

                if ((int)eggs.size() < maxEggsNow) {
                    if (consumeScheduledDrop(swarmBlueDropTicks, swarmTicksRemaining)) {
                        trySpawnEgg(maxEggsNow, 2);
                        spawnCooldown = 12;
                    } else if (consumeScheduledDrop(swarmRedDropTicks, swarmTicksRemaining)) {
                        trySpawnEgg(maxEggsNow, 1);
                        spawnCooldown = 12;
                    }
                }
            } else {
                if (swarmCooldown > 0) {
                    swarmCooldown--;
                } else if ((rand() % 50) == 0) {
                    swarmTicksRemaining = 140;
                    swarmYellowBudget = rollSwarmYellowCount();
                    scheduleSwarmSpecialDrops(swarmTicksRemaining);
                    swarmCooldown = 200;
                    spawnCooldown = 0;
                    maxEggsNow = MAX_ACTIVE_EGGS;
                }
            }

            if (spawnCooldown > 0) {
                spawnCooldown--;
            } else if ((int)eggs.size() < maxEggsNow) {
                trySpawnEgg(maxEggsNow, 0);
                spawnCooldown = (swarmTicksRemaining > 0) ? 12 : 45;
            }

            for (size_t i = 0; i < eggs.size(); i++) {
                if (eggs[i].hasPrev) {
                    clearEggCell(eggs[i].prevX, eggs[i].prevY);
                }
            }

            for (size_t i = 0; i < eggs.size() && !gameOver; ) {
                Egg& e = eggs[i];
                e.y += e.speed;
                e.speed += 0.01f;

                if (e.y >= 1.0f) {
                    float candidateX = e.x;
                    if (e.isYellow) {
                        float targetX = basket.x + (basketWidth / 2.0f);
                        float dx = targetX - e.x;

                        float fallSpan = (float)(basket.y - 1);
                        float fallProgress = (fallSpan > 0.0f) ? ((e.y - 1.0f) / fallSpan) : 1.0f;
                        if (fallProgress < 0.0f) fallProgress = 0.0f;
                        if (fallProgress > 1.0f) fallProgress = 1.0f;

                        float ramp = fallProgress * fallProgress;
                        float homingSpeed = e.minHomingSpeed + (e.maxHomingSpeed - e.minHomingSpeed) * ramp;

                        if (fabs(dx) <= homingSpeed) {
                            candidateX = targetX;
                        } else {
                            candidateX += (dx > 0 ? homingSpeed : -homingSpeed);
                        }
                    } else {
                        candidateX += e.driftX;
                        if (candidateX < 1.0f) {
                            candidateX = 1.0f;
                            e.driftX = -e.driftX;
                        } else if (candidateX > (float)(WIDTH - 2)) {
                            candidateX = (float)(WIDTH - 2);
                            e.driftX = -e.driftX;
                        }
                    }

                    if (candidateX < 1.0f) candidateX = 1.0f;
                    if (candidateX > (float)(WIDTH - 2)) candidateX = (float)(WIDTH - 2);
                    e.x = candidateX;
                }

                int intEggX = (int)e.x;
                int intEggY = (int)e.y;

                bool removed = false;

                if (intEggY == basket.y) {
                    if (intEggX >= basket.x && intEggX < basket.x + basketWidth) {
                        float scoreMultiplier = getSpeedMultiplier(score);

                        if (e.isBlue) {
                            score += (int)(100 * scoreMultiplier);
                            basketWidth += 2;
                            if (basketWidth > MAX_BASKET_WIDTH) basketWidth = MAX_BASKET_WIDTH;
                            if (basket.x + basketWidth > WIDTH - 1) {
                                basket.x = WIDTH - 1 - basketWidth;
                            }
                        } else if (e.isSpecial) {
                            score += (int)(50 * scoreMultiplier);
                            lives++;
                        } else if (e.isYellow) {
                            score -= (int)(50 * scoreMultiplier);
                            if (score < 0) {
                                score = 0;
                                lives--;
                            }

                            if (basketWidth > MIN_BASKET_WIDTH) {
                                basketWidth -= 2;
                                if (basketWidth < MIN_BASKET_WIDTH) {
                                    basketWidth = MIN_BASKET_WIDTH;
                                }
                            } else {
                                lives -= 2;
                            }

                            if (lives <= 0) {
                                lives = 0;
                                gameOver = true;
                            }
                        } else {
                            score += (int)(10 * scoreMultiplier);
                        }

                        clearEggCell(intEggX, intEggY);
                        eggs.erase(eggs.begin() + i);
                        removed = true;
                    }
                } else if (intEggY >= HEIGHT - 1) {
                    if (!e.isSpecial && !e.isBlue && !e.isYellow) {
                        lives--;
                    }

                    clearEggCell(intEggX, intEggY);
                    eggs.erase(eggs.begin() + i);
                    removed = true;

                    if (lives <= 0) {
                        lives = 0;
                        gameOver = true;
                    }
                }

                if (!removed) {
                    e.prevX = intEggX;
                    e.prevY = intEggY;
                    e.hasPrev = (intEggY >= 1 && intEggY < HEIGHT - 1);
                    i++;
                }
            }

            if (!gameOver && eggs.empty()) {
                trySpawnEgg(maxEggsNow, 0);
            }

            bool swarmActive = (swarmTicksRemaining > 0);
            if (score != prevScore || lives != prevLives || swarmActive != prevSwarmActive) {
                cout << "\033[1;1H\033[2KScore: " << score
                     << "  |  Lives: " << string(max<int>(0, lives), 'O')
                     << (swarmActive ? "  |  [SWARM!]" : "");
                prevScore = score;
                prevLives = lives;
                prevSwarmActive = swarmActive;
            }

            if (basket.x != prevBasket.x || basketWidth != prevBasketWidth) {
                moveCursor(prevBasket.x, prevBasket.y);
                cout << string(prevBasketWidth, ' ') << flush;
            }
            moveCursor(basket.x, basket.y);
            string basketStr = "|" + string(basketWidth - 2, '=') + "|";
            cout << basketStr;

            if (!gameOver) {
                for (size_t i = 0; i < eggs.size(); i++) {
                    const Egg& e = eggs[i];
                    int intEggX = (int)e.x;
                    int intEggY = (int)e.y;
                    if (intEggY >= 1 && intEggY < HEIGHT - 1) {
                        moveCursor(intEggX, intEggY);
                        if (e.isBlue) {
                            cout << "\033[34mO\033[0m";
                        } else if (e.isSpecial) {
                            cout << "\033[31mO\033[0m";
                        } else if (e.isYellow) {
                            cout << "\033[33mO\033[0m";
                        } else {
                            cout << "O";
                        }
                    }
                }
            }

            cout << flush;
            this_thread::sleep_for(chrono::milliseconds(50));
        }

        restoreTerminal();
        cout << "\033[" << (HEIGHT + 3) << ";1H\n";
        cout << "GAME OUT OF LIVES! Final Score: " << score << "\n";
    }
};

int main() {
    srand(time(0));
    EggCatchingGame game;
    game.run();
    return 0;
}
