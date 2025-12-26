// lab3.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <windows.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <ctime>
#include <cstdlib>
#include <conio.h>
#include <memory>

using namespace std;

// ================= Console =================
class Console {
public:
    static void SetCursor(int x, int y) {
        COORD p{ (SHORT)x, (SHORT)y };
        SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), p);
    }

    static void SetColor(WORD c) {
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c);
    }

    static void ClearChar(int x, int y) {
        SetCursor(x, y);
        cout << ' ';
    }

    static int Width() {
        CONSOLE_SCREEN_BUFFER_INFO c;
        GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &c);
        return c.srWindow.Right - c.srWindow.Left + 1;
    }

    static int Height() {
        CONSOLE_SCREEN_BUFFER_INFO c;
        GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &c);
        return c.srWindow.Bottom - c.srWindow.Top + 1;
    }
};

// ================= Utility =================
char RandomLetter() {
    return 'A' + rand() % 26;
}

// ================= Abstract Figure =================
class Figure {
public:
    virtual void Update(ULONGLONG now) = 0;
    virtual void Draw() = 0;
    virtual void Erase() = 0;
    virtual bool IsAlive() const = 0;
    virtual ~Figure() {}
};

// ================= Symbol =================
class Symbol {
    char value;
public:
    Symbol() { value = RandomLetter(); }
    char Get() const { return value; }
};

// ================= Line =================
class Line : public Figure {
    int length;
    int yStart;
    WORD color;
    vector<Symbol> symbols;

    int x;
    ULONGLONG lastMove;
    int stepDelay;

    int explodeChance;
    int minR, maxR;
    bool alive;

    const int dx[7] = { 1,0,2,1,0,2,1 };
    const int dy[7] = { 0,1,1,2,3,3,4 };

public:
    Line(int len, int y, WORD col, int speed,
        int prob, int minr, int maxr)
        : length(len), yStart(y), color(col),
        x(-3), lastMove(0),
        explodeChance(prob),
        minR(minr), maxR(maxr),
        alive(true)
    {
        stepDelay = 1000 / speed;
        for (int i = 0; i < length; ++i)
            symbols.emplace_back();
    }

    // returns true if explosion happened this step
    bool UpdateAndCheckExplosion(ULONGLONG now) {
        if (!alive) return false;

        if (now - lastMove >= (ULONGLONG)stepDelay) {
            Erase();
            x++;
            lastMove = now;

            bool exploded = false;
            if ((rand() % 1000) < explodeChance) {
                Shorten();
                exploded = true;
            }

            if (x > Console::Width())
                alive = false;

            return exploded;
        }
        return false;
    }

    void Update(ULONGLONG) override {}

    void Draw() override {
        if (!alive) return;
        Console::SetColor(color);
        for (int i = 0; i < length; ++i) {
            int px = x + dx[i % 7];
            int py = yStart + dy[i % 7];
            if (px >= 0 && px < Console::Width() &&
                py >= 0 && py < Console::Height()) {
                Console::SetCursor(px, py);
                cout << symbols[i].Get();
            }
        }
    }

    void Erase() override {
        for (int i = 0; i < length; ++i) {
            int px = x + dx[i % 7];
            int py = yStart + dy[i % 7];
            if (px >= 0 && px < Console::Width() &&
                py >= 0 && py < Console::Height()) {
                Console::ClearChar(px, py);
            }
        }
    }

    bool IsAlive() const override { return alive; }

    void Shorten() {
        if (length > 0) length--;
        if (length == 0) alive = false;
    }

    int HeadX() const { return x + 1; }
    int HeadY() const { return yStart; }
    int MinR() const { return minR; }
    int MaxR() const { return maxR; }
};

// ================= Explosion =================
class Explosion : public Figure {
    int cx, cy;
    int minR, maxR;
    int radius;
    ULONGLONG lastStep;
    bool alive;

public:
    Explosion(int x, int y, int minr, int maxr)
        : cx(x), cy(y), minR(minr), maxR(maxr),
        radius(0), lastStep(0), alive(true) {
    }

    void Update(ULONGLONG now) override {
        if (!alive) return;
        if (now - lastStep >= 500) { // 2 cells per second
            lastStep = now;
            radius++;
            if (radius > maxR)
                alive = false;
        }
    }

    void Draw() override {
        if (!alive) return;
        Console::SetColor((rand() % 14) + 1);

        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                int dist = abs(dx) + abs(dy);
                if (dist >= minR && dist <= radius) {
                    int x = cx + dx;
                    int y = cy + dy;
                    if (x >= 0 && x < Console::Width() &&
                        y >= 0 && y < Console::Height()) {
                        Console::SetCursor(x, y);
                        cout << RandomLetter();
                    }
                }
            }
        }
    }

    void Erase() override {
        for (int dy = -maxR; dy <= maxR; ++dy) {
            for (int dx = -maxR; dx <= maxR; ++dx) {
                int x = cx + dx;
                int y = cy + dy;
                if (x >= 0 && x < Console::Width() &&
                    y >= 0 && y < Console::Height()) {
                    Console::ClearChar(x, y);
                }
            }
        }
    }

    bool IsAlive() const override { return alive; }
};

// ================= Application Manager =================
class ApplicationManager {
    int frequency, speed, length;
    int probability, minR, maxR;
    bool epilepsy;

    vector<unique_ptr<Line>> lines;
    vector<unique_ptr<Explosion>> explosions;

    ULONGLONG secondStart;

public:
    void DialogInput() {
        do { cout << "Frequency (1-30): "; cin >> frequency; } while (frequency < 1 || frequency > 30);
        do { cout << "Speed (1-30): "; cin >> speed; } while (speed < 1 || speed > 30);
        do { cout << "Length (1-30): "; cin >> length; } while (length < 1 || length > 30);

        char c;
        cout << "Epilepsy mode (Y/N): "; cin >> c;
        epilepsy = (c == 'Y' || c == 'y');

        do { cout << "Explosion probability (1-1000): "; cin >> probability; } while (probability < 1 || probability > 1000);

        do { cout << "Min radius (1-10): "; cin >> minR; } while (minR < 1 || minR > 10);

        do { cout << "Max radius (>=min, <=10): "; cin >> maxR; } while (maxR < minR || maxR > 10);
    }

    void Run() {
        system("cls");
        srand((unsigned)time(nullptr));
        secondStart = GetTickCount64();

        while (true) {
            if (_kbhit() && _getch() == 27)
                return;

            ULONGLONG now = GetTickCount64();

            if (now - secondStart >= 1000) {
                secondStart += 1000;
                vector<int> delays;
                for (int i = 0; i < frequency; ++i)
                    delays.push_back(rand() % 1000);
                sort(delays.begin(), delays.end());

                for (int d : delays) {
                    int y = rand() % (Console::Height() - 6);
                    WORD col = epilepsy ? (rand() % 14 + 1) : FOREGROUND_GREEN;
                    lines.push_back(make_unique<Line>(
                        length, y, col, speed, probability, minR, maxR
                    ));
                }
            }

            // Lines
            for (auto it = lines.begin(); it != lines.end();) {
                Line& l = *(*it);
                bool exploded = l.UpdateAndCheckExplosion(now);

                if (exploded) {
                    explosions.push_back(
                        make_unique<Explosion>(
                            l.HeadX(), l.HeadY(), l.MinR(), l.MaxR()
                        )
                    );
                }

                if (!l.IsAlive()) {
                    l.Erase();
                    it = lines.erase(it);
                }
                else {
                    l.Draw();
                    ++it;
                }
            }

            // Explosions
            for (auto it = explosions.begin(); it != explosions.end();) {
                Explosion& e = *(*it);
                e.Update(now);
                if (!e.IsAlive()) {
                    e.Erase();
                    it = explosions.erase(it);
                }
                else {
                    e.Draw();
                    ++it;
                }
            }

            Sleep(1);
        }
    }
};

// ================= main =================
int main() {
    ApplicationManager app;
    app.DialogInput();
    app.Run();
    return 0;
}



// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu

// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file
