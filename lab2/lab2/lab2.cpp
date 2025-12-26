// lab2.cpp : This file contains the 'main' function. Program execution begins and ends there.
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

// ================= Symbol =================
class Symbol {
    char value;
public:
    Symbol() { value = 'A' + rand() % 26; }
    char Get() const { return value; }
};

// ================= Line =================
class Line {
    int length;
    int yStart;
    WORD color;
    vector<Symbol> symbols;

    // Vertical diamond vertex pattern
    const int dx[7] = { 1, 0, 2, 1, 0, 2, 1 };
    const int dy[7] = { 0, 1, 1, 2, 3, 3, 4 };

public:
    Line(int len, int y, WORD col)
        : length(len), yStart(y), color(col) {
        for (int i = 0; i < length; ++i)
            symbols.emplace_back();
    }

    void Draw(int baseX) {
        Console::SetColor(color);
        int screenH = Console::Height();
        int screenW = Console::Width();

        for (int i = 0; i < length; ++i) {
            int x = baseX + dx[i % 7];
            int y = yStart + dy[i % 7];
            if (x >= 0 && x < screenW && y >= 0 && y < screenH) {
                Console::SetCursor(x, y);
                cout << symbols[i].Get();
            }
        }
    }

    void Erase(int baseX) {
        int screenH = Console::Height();
        int screenW = Console::Width();

        for (int i = 0; i < length; ++i) {
            int x = baseX + dx[i % 7];
            int y = yStart + dy[i % 7];
            if (x >= 0 && x < screenW && y >= 0 && y < screenH) {
                Console::ClearChar(x, y);
            }
        }
    }
};

// ================= Active Line =================
struct ActiveLine {
    Line line;
    int x;
    ULONGLONG lastStepTime;
    bool started;
    ULONGLONG startTime;

    ActiveLine(Line&& l, ULONGLONG st)
        : line(move(l)), x(-3),
        lastStepTime(0), started(false),
        startTime(st) {
    }
};

// ================= Application Manager =================
class ApplicationManager {
    int frequency;
    int speed;
    int length;
    bool epilepsy;

    vector<unique_ptr<ActiveLine>> activeLines;
    ULONGLONG secondStart;

public:
    ApplicationManager()
        : frequency(1), speed(10), length(4),
        epilepsy(false), secondStart(GetTickCount64()) {
    }

    void DialogInput() {
        do {
            cout << "Line frequency (1-30): ";
            cin >> frequency;
        } while (frequency < 1 || frequency > 30);

        do {
            cout << "Line speed (1-30): ";
            cin >> speed;
        } while (speed < 1 || speed > 30);

        do {
            cout << "Line length (1-30): ";
            cin >> length;
        } while (length < 1 || length > 30);

        char e;
        do {
            cout << "Epilepsy mode (Y/N): ";
            cin >> e;
        } while (e != 'Y' && e != 'y' && e != 'N' && e != 'n');

        epilepsy = (e == 'Y' || e == 'y');
    }

    WORD RandomColor() {
        return (rand() % 14) + 1;
    }

    void ScheduleNewSecond() {
        vector<int> delays;
        for (int i = 0; i < frequency; ++i)
            delays.push_back(rand() % 1000);

        sort(delays.begin(), delays.end());

        for (int d : delays) {
            int y = rand() % (Console::Height() - 6);
            WORD col = epilepsy ? RandomColor() : FOREGROUND_GREEN;
            Line line(length, y, col);

            activeLines.push_back(
                make_unique<ActiveLine>(move(line), secondStart + d)
            );
        }
    }

    void Run() {
        system("cls");
        srand((unsigned)time(nullptr));

        int delayPerStep = 1000 / speed;
        secondStart = GetTickCount64();
        ScheduleNewSecond();

        while (true) {
            if (_kbhit() && _getch() == 27)
                return; // ESC

            ULONGLONG now = GetTickCount64();

            if (now - secondStart >= 1000) {
                secondStart += 1000;
                ScheduleNewSecond();
            }

            for (auto it = activeLines.begin(); it != activeLines.end();) {
                ActiveLine& al = *(*it);

                if (!al.started) {
                    if (now >= al.startTime) {
                        al.started = true;
                        al.lastStepTime = now;
                    }
                    ++it;
                    continue;
                }

                if (now - al.lastStepTime >= (ULONGLONG)delayPerStep) {
                    al.line.Erase(al.x);
                    al.x++;
                    al.lastStepTime = now;

                    if (al.x > Console::Width()) {
                        it = activeLines.erase(it);
                        continue;
                    }

                    al.line.Draw(al.x);
                }
                ++it;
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
