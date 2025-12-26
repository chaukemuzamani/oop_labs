// lab4.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <windows.h>
#include <iostream>
#include <ctime>
#include <cstdlib>
#include <conio.h>
#include <stdexcept>

using namespace std;

// =======================================================
// ABSTRACT LIST
// =======================================================
template<typename T>
class List {
public:
    virtual void add(const T& value) = 0;
    virtual void add(const T& value, size_t index) = 0;
    virtual void remove(size_t index) = 0;
    virtual T& get(size_t index) = 0;
    virtual size_t size() const = 0;
    virtual ~List() {}
};

// =======================================================
// LINKED LIST (RULE OF THREE)
// =======================================================
template<typename T>
class LinkedList : public List<T> {
    struct Node {
        T value;
        Node* next;
        Node(const T& v, Node* n = nullptr) : value(v), next(n) {}
    };

    Node* head;
    size_t count;

    void clear() {
        while (head) {
            Node* t = head;
            head = head->next;
            delete t;
        }
        count = 0;
    }

public:
    LinkedList() : head(nullptr), count(0) {}

    LinkedList(const LinkedList& other) : head(nullptr), count(0) {
        Node* cur = other.head;
        while (cur) {
            add(cur->value);
            cur = cur->next;
        }
    }

    LinkedList& operator=(const LinkedList& other) {
        if (this == &other) return *this;
        clear();
        Node* cur = other.head;
        while (cur) {
            add(cur->value);
            cur = cur->next;
        }
        return *this;
    }

    ~LinkedList() override { clear(); }

    size_t size() const override { return count; }

    void add(const T& value) override { add(value, count); }

    void add(const T& value, size_t index) override {
        if (index > count) throw out_of_range("LinkedList add");
        if (index == 0) head = new Node(value, head);
        else {
            Node* cur = head;
            for (size_t i = 0; i < index - 1; ++i) cur = cur->next;
            cur->next = new Node(value, cur->next);
        }
        ++count;
    }

    void remove(size_t index) override {
        if (index >= count) throw out_of_range("LinkedList remove");
        Node* del;
        if (index == 0) {
            del = head;
            head = head->next;
        }
        else {
            Node* cur = head;
            for (size_t i = 0; i < index - 1; ++i) cur = cur->next;
            del = cur->next;
            cur->next = del->next;
        }
        delete del;
        --count;
    }

    T& get(size_t index) override {
        if (index >= count) throw out_of_range("LinkedList get");
        Node* cur = head;
        for (size_t i = 0; i < index; ++i) cur = cur->next;
        return cur->value;
    }
};

// =======================================================
// ARRAY LIST
// =======================================================
template<typename T>
class ArrayList : public List<T> {
    T* data;
    size_t count, capacity;

    void resize(size_t newCap) {
        T* ndata = new T[newCap];
        for (size_t i = 0; i < count; ++i) ndata[i] = data[i];
        delete[] data;
        data = ndata;
        capacity = newCap;
    }

public:
    ArrayList() : data(nullptr), count(0), capacity(0) {}
    ~ArrayList() override { delete[] data; }

    size_t size() const override { return count; }

    void add(const T& value) override { add(value, count); }

    void add(const T& value, size_t index) override {
        if (index > count) throw out_of_range("ArrayList add");
        if (count == capacity) resize(capacity == 0 ? 4 : capacity * 2);
        for (size_t i = count; i > index; --i) data[i] = data[i - 1];
        data[index] = value;
        ++count;
    }

    void remove(size_t index) override {
        if (index >= count) throw out_of_range("ArrayList remove");
        for (size_t i = index; i + 1 < count; ++i) data[i] = data[i + 1];
        --count;
    }

    T& get(size_t index) override {
        if (index >= count) throw out_of_range("ArrayList get");
        return data[index];
    }
};

// =======================================================
// CONSOLE
// =======================================================
class Console {
public:
    static void SetCursor(int x, int y) {
        COORD p{ (SHORT)x, (SHORT)y };
        SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), p);
    }
    static void Clear(int x, int y) {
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
    static void SetColor(WORD c) { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c); }
};

// =======================================================
// SYMBOL
// =======================================================
class Symbol {
    char v;
public:
    Symbol() : v('A' + rand() % 26) {}
    char Get() const { return v; }
};

// =======================================================
// LINE
// =======================================================
class Line {
    int length, y;
    LinkedList<Symbol> symbols;
    WORD color;

    const int dx[7] = { 1,0,2,1,0,2,1 };
    const int dy[7] = { 0,1,1,2,3,3,4 };

public:
    Line(int len = 0, int y_ = 0, WORD col = FOREGROUND_GREEN)
        : length(len), y(y_), color(col) {
        for (int i = 0; i < length; ++i) symbols.add(Symbol());
    }

    void Draw(int x) {
        Console::SetColor(color);
        for (int i = 0; i < length; ++i) {
            Console::SetCursor(x + dx[i % 7], y + dy[i % 7]);
            cout << symbols.get(i).Get();
        }
    }

    void Erase(int x) {
        for (int i = 0; i < length; ++i)
            Console::Clear(x + dx[i % 7], y + dy[i % 7]);
    }
};

// =======================================================
// ACTIVE LINE
// =======================================================
struct ActiveLine {
    Line line;
    int x;
    bool started;
    ULONGLONG startTime, lastStep;

    ActiveLine(Line l = Line(), ULONGLONG st = 0)
        : line(l), x(-3), started(false),
        startTime(st), lastStep(0) {
    }
};

// =======================================================
// APPLICATION MANAGER
// =======================================================
class ApplicationManager {
    int frequency, speed, length;
    bool epilepsy;
    LinkedList<ActiveLine> lines;
    ULONGLONG secondStart;

    WORD RandomColor() { return 1 + rand() % 14; }

public:
    void Input() {
        char e;
        do {
            cout << "Frequency (1-30): "; cin >> frequency;
        } while (frequency < 1 || frequency > 30);

        do {
            cout << "Speed (1-30): "; cin >> speed;
        } while (speed < 1 || speed > 30);

        do {
            cout << "Length (1-30): "; cin >> length;
        } while (length < 1 || length > 30);

        do {
            cout << "Epilepsy mode (Y/N): "; cin >> e;
        } while (e != 'Y' && e != 'y' && e != 'N' && e != 'n');

        epilepsy = (e == 'Y' || e == 'y');
    }

    void Run() {
        system("cls");
        srand((unsigned)time(nullptr));
        secondStart = GetTickCount64();
        int stepDelay = 1000 / speed;

        while (true) {
            if (_kbhit() && _getch() == 27) return;

            ULONGLONG now = GetTickCount64();

            if (now - secondStart >= 1000) {
                secondStart += 1000;

                ArrayList<int> delays;
                for (int i = 0; i < frequency; ++i)
                    delays.add(rand() % 1000);

                // manual sort
                for (size_t i = 0; i < delays.size(); ++i)
                    for (size_t j = i + 1; j < delays.size(); ++j)
                        if (delays.get(j) < delays.get(i)) {
                            int t = delays.get(i);
                            delays.get(i) = delays.get(j);
                            delays.get(j) = t;
                        }

                for (size_t i = 0; i < delays.size(); ++i) {
                    int maxY = Console::Height() - 6;
                    if (maxY < 0) maxY = 0;
                    int y = rand() % (maxY + 1);

                    WORD color = epilepsy ? RandomColor() : FOREGROUND_GREEN;

                    lines.add(ActiveLine(Line(length, y, color),
                        secondStart + delays.get(i)));
                }
            }

            for (size_t i = 0; i < lines.size();) {
                ActiveLine& l = lines.get(i);

                if (!l.started && now >= l.startTime) {
                    l.started = true;
                    l.lastStep = now;
                }

                if (l.started && now - l.lastStep >= (ULONGLONG)stepDelay) {
                    l.line.Erase(l.x);
                    l.x++;
                    l.lastStep = now;

                    if (l.x > Console::Width()) {
                        lines.remove(i);
                        continue;
                    }
                    l.line.Draw(l.x);
                }
                ++i;
            }

            Sleep(1);
        }
    }
};

// =======================================================
// MAIN
// =======================================================
int main() {
    try {
        ApplicationManager app;
        app.Input();
        app.Run();
    }
    catch (const exception& e) {
        system("cls");
        cout << "Runtime error: " << e.what() << endl;
        system("pause");
    }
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
