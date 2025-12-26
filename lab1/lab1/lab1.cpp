// lab1.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <windows.h>
#include <iostream>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <conio.h>

using namespace std;

// ================= Console helper =================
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

    // Vertex pattern for vertical diamonds (repeating)
    const int dx[7] = { 1, 0, 2, 1, 0, 2, 1 };
    const int dy[7] = { 0, 1, 1, 2, 3, 3, 4 };

public:
    Line(int len, int y, WORD col)
        : length(len), yStart(y), color(col) {
        for (int i = 0; i < length; ++i)
            symbols.emplace_back(); // generate ONCE
    }

    void DrawStep(int baseX) {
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

    void EraseStep(int baseX) {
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

// ================= Application Manager =================
class ApplicationManager {
    int speed;
    int length;
    bool epilepsy;

public:
    ApplicationManager() : speed(10), length(4), epilepsy(false) {}

    void DialogInput() {
        do {
            cout << "Line Speed (1-30): ";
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

    void Run() {
        system("cls");
        srand((unsigned)time(nullptr));

        int delay = 1000 / speed;
        int screenW = Console::Width();
        int screenH = Console::Height();

        while (true) {
            if (_kbhit() && _getch() == 27)
                return; // ESC exits

            int y = rand() % (screenH - 6);
            WORD color = epilepsy ? RandomColor() : FOREGROUND_GREEN;

            Line line(length, y, color);

            for (int x = -3; x < screenW; ++x) {
                if (_kbhit() && _getch() == 27)
                    return;

                line.DrawStep(x);
                Sleep(delay);
                line.EraseStep(x);
            }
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
