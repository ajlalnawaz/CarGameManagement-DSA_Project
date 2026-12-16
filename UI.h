#pragma once
// ============================================================================
//  UI.h  -  small console helper layer (colours, cursor, boxes, menus)
//  Everything that touches the Windows console lives here so the rest of the
//  project stays clean.
// ============================================================================
#ifndef NOMINMAX
#define NOMINMAX            // stop Windows.h from defining min/max macros
#endif
#include <Windows.h>
#include <conio.h>
#include <iostream>
#include <string>
using namespace std;

// ---- colour constants (console attribute values) ---------------------------
enum Colour {
    C_BLACK = 0, C_BLUE = 1, C_GREEN = 2, C_CYAN = 3, C_RED = 4, C_MAGENTA = 5,
    C_YELLOW = 6, C_WHITE = 7, C_GRAY = 8, C_LBLUE = 9, C_LGREEN = 10,
    C_LCYAN = 11, C_LRED = 12, C_LMAGENTA = 13, C_LYELLOW = 14, C_BWHITE = 15
};

// ---- key codes returned by readKey() ---------------------------------------
enum KeyCode {
    K_NONE = 0, K_ENTER = 13, K_ESC = 27,
    K_UP = 1001, K_DOWN = 1002, K_LEFT = 1003, K_RIGHT = 1004
};

// ---- CP437 box-drawing characters ------------------------------------------
const char BOX_H = (char)205, BOX_V = (char)186;
const char BOX_TL = (char)201, BOX_TR = (char)187, BOX_BL = (char)200, BOX_BR = (char)188;
const char LINE_H = (char)196, LINE_V = (char)179, DOT = (char)250;

namespace ui {

inline HANDLE out() { return GetStdHandle(STD_OUTPUT_HANDLE); }

inline void setColor(int c) { SetConsoleTextAttribute(out(), (WORD)c); }

inline void gotoxy(int x, int y) {
    COORD c; c.X = (SHORT)x; c.Y = (SHORT)y;
    SetConsoleCursorPosition(out(), c);
}

inline void showCursor(bool show) {
    CONSOLE_CURSOR_INFO info;
    GetConsoleCursorInfo(out(), &info);
    info.bVisible = show ? TRUE : FALSE;
    SetConsoleCursorInfo(out(), &info);
}

inline int width() {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(out(), &csbi))
        return csbi.srWindow.Right - csbi.srWindow.Left + 1;
    return 100;
}

// Clears the whole screen using the console API (no flicker, no spawned process).
inline void clearScreen() {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    DWORD written;
    COORD home = { 0, 0 };
    if (!GetConsoleScreenBufferInfo(out(), &csbi)) { system("cls"); return; }
    DWORD cells = (DWORD)csbi.dwSize.X * csbi.dwSize.Y;
    FillConsoleOutputCharacterA(out(), ' ', cells, home, &written);
    FillConsoleOutputAttribute(out(), C_WHITE, cells, home, &written);
    SetConsoleCursorPosition(out(), home);
    setColor(C_WHITE);
}

// Tries to give the game a roomy window (works in classic console hosts).
inline void init() {
    SetConsoleCP(437);
    SetConsoleOutputCP(437);
    SetConsoleTitleA("2D Car Game Management System");
    system("mode con: cols=110 lines=46");
    showCursor(false);
    clearScreen();
}

// Reads one key and normalises arrow keys (which arrive as 2 bytes).
inline int readKey() {
    int c = _getch();
    if (c == 0 || c == 224) {
        int c2 = _getch();
        switch (c2) {
        case 72: return K_UP;
        case 80: return K_DOWN;
        case 75: return K_LEFT;
        case 77: return K_RIGHT;
        }
        return K_NONE;
    }
    return c;
}

inline void print(int x, int y, const string& s, int colour) {
    gotoxy(x, y);
    setColor(colour);
    cout << s;
}

// Prints text centred on the given row.
inline void center(int y, const string& s, int colour) {
    int x = (width() - (int)s.size()) / 2;
    if (x < 0) x = 0;
    print(x, y, s, colour);
}

inline string pad(const string& s, int w) {
    if ((int)s.size() >= w) return s.substr(0, w);
    return s + string(w - s.size(), ' ');
}

inline string repeat(char ch, int n) { return string(n > 0 ? n : 0, ch); }

inline void box(int x, int y, int w, int h, int colour) {
    setColor(colour);
    gotoxy(x, y);         cout << BOX_TL << repeat(BOX_H, w - 2) << BOX_TR;
    for (int i = 1; i < h - 1; ++i) {
        gotoxy(x, y + i);     cout << BOX_V << string(w - 2, ' ') << BOX_V;
    }
    gotoxy(x, y + h - 1); cout << BOX_BL << repeat(BOX_H, w - 2) << BOX_BR;
}

// The title banner shown on every screen (the text can be changed per application).
inline string& bannerTitle() { static string t = "2 D   C A R   G A M E   M A N A G E M E N T"; return t; }

inline void banner() {
    const string title = bannerTitle();
    int w = (int)title.size() + 12;
    int x = (width() - w) / 2;
    box(x, 1, w, 3, C_LCYAN);
    print(x + (w - (int)title.size()) / 2, 2, title, C_LYELLOW);
}

inline void footer(const string& text) {
    center(43, text, C_GRAY);
}

inline void waitForKey(const string& prompt = "Press any key to continue...") {
    center(43, prompt, C_GRAY);
    readKey();
}

// Reads a line of text with the cursor visible.
inline string readLine(int x, int y, int colour) {
    gotoxy(x, y);
    setColor(colour);
    showCursor(true);
    string s;
    getline(cin, s);
    showCursor(false);
    return s;
}

inline string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Vertical menu: Up/Down (or W/S, or number keys) to move, Enter to choose.
// Returns the chosen index, or -1 when Esc is pressed.
inline int menu(const string& heading, const string items[], int n, int sel = 0) {
    clearScreen();
    banner();
    center(6, heading, C_LGREEN);

    int itemW = 34;
    int x = (width() - itemW) / 2;
    int y0 = 9;
    box(x - 3, y0 - 2, itemW + 6, n * 2 + 3, C_GRAY);

    while (true) {
        for (int i = 0; i < n; ++i) {
            string label = " " + to_string(i + 1) + ".  " + items[i];
            if (i == sel) print(x, y0 + i * 2, pad(label, itemW), 0x2F);   // white on green
            else          print(x, y0 + i * 2, pad(label, itemW), C_WHITE);
        }
        footer("Up/Down: move     Enter: select     Esc: back");
        int k = readKey();
        if (k == K_UP || k == 'w' || k == 'W')        sel = (sel + n - 1) % n;
        else if (k == K_DOWN || k == 's' || k == 'S') sel = (sel + 1) % n;
        else if (k >= '1' && k < '1' + n)             return k - '1';
        else if (k == K_ENTER)                        return sel;
        else if (k == K_ESC)                          return -1;
    }
}

} // namespace ui
