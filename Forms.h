#pragma once
// ============================================================================
//  Forms.h  -  input forms, messages and paged tables built on UI.h
// ============================================================================
#include <string>
#include "UI.h"
#include "Entities.h"
using namespace std;

inline void notice(const string& msg, int colour = C_LGREEN) {
    ui::print(0, 39, string(ui::width(), ' '), C_WHITE);
    ui::center(39, msg, colour);
    ui::waitForKey();
}

inline bool confirmYesNo(const string& question) {
    ui::print(0, 39, string(ui::width(), ' '), C_WHITE);
    ui::center(39, question + "  (Y / N)", C_LYELLOW);
    while (true) {
        int k = ui::readKey();
        if (k == 'y' || k == 'Y') return true;
        if (k == 'n' || k == 'N' || k == K_ESC) return false;
    }
}

// one-line number prompt at the bottom of the screen
inline bool quickNumber(const string& label, long lo, long hi, long& out) {
    while (true) {
        ui::print(0, 38, string(ui::width(), ' '), C_WHITE);
        string prompt = label + " (" + to_string(lo) + "-" + to_string(hi) + ", Enter = cancel): ";
        ui::print(6, 38, prompt, C_LYELLOW);
        string s = ui::trim(ui::readLine(6 + (int)prompt.size(), 38, C_BWHITE));
        ui::print(0, 38, string(ui::width(), ' '), C_WHITE);
        if (s.empty()) return false;
        try {
            size_t pos = 0;
            long v = stol(s, &pos);
            if (pos == s.size() && v >= lo && v <= hi) { out = v; return true; }
        }
        catch (...) {}
        ui::print(6, 39, "Please enter a whole number from " + to_string(lo) + " to " + to_string(hi), C_LRED);
    }
}

// sequential form: every call asks one field and moves two rows down
class Form {
public:
    int y;
    Form(const string& heading) {
        ui::clearScreen();
        ui::banner();
        ui::center(6, heading, C_LGREEN);
        y = 9;
    }
    string text(const string& label, size_t maxLen = 20, const string& keep = "") {
        ui::print(10, y, label + ": ", C_WHITE);
        if (!keep.empty()) ui::print(10 + (int)label.size() + 4 + (int)maxLen, y, "(Enter = keep \"" + keep + "\")", C_GRAY);
        string s = cleanText(ui::trim(ui::readLine(10 + (int)label.size() + 2, y, C_BWHITE)));
        if (s.size() > maxLen) s = s.substr(0, maxLen);
        y += 2;
        return s;
    }
    // returns false when left blank and there is no current value to keep
    bool number(const string& label, long lo, long hi, long& out, bool hasCurrent = false) {
        while (true) {
            ui::print(0, y, string(ui::width(), ' '), C_WHITE);
            string hint = "(" + to_string(lo) + "-" + to_string(hi) + (hasCurrent ? ", Enter = keep " + to_string(out) : "") + ")";
            ui::print(10, y, label + ": ", C_WHITE);
            ui::print(10 + (int)label.size() + 14, y, hint, C_GRAY);
            string s = ui::trim(ui::readLine(10 + (int)label.size() + 2, y, C_BWHITE));
            ui::print(0, y + 1, string(ui::width(), ' '), C_WHITE);
            if (s.empty()) { y += 2; return hasCurrent; }
            try {
                size_t pos = 0;
                long v = stol(s, &pos);
                if (pos == s.size() && v >= lo && v <= hi) { out = v; y += 2; return true; }
            }
            catch (...) {}
            ui::print(10, y + 1, "Please enter a whole number from " + to_string(lo) + " to " + to_string(hi), C_LRED);
        }
    }
    string password(const string& label) {
        ui::print(10, y, label + ": ", C_WHITE);
        ui::setColor(C_BWHITE);
        ui::showCursor(true);
        string s;
        while (true) {
            int c = _getch();
            if (c == 13) break;
            if (c == 8) { if (!s.empty()) { s.erase(s.size() - 1); cout << "\b \b"; } }
            else if (c >= 32 && c < 127 && s.size() < 20) { s += (char)c; cout << '*'; }
        }
        ui::showCursor(false);
        y += 2;
        return s;
    }
};

// Paged table.  Left/Right turn pages.  Any other key is returned to the caller,
// so the caller can treat letters as commands (A = add, D = delete ...).
inline int pagedList(const string& title, const string& header, const string* lines, int n,
    const string& hint, int pageSize = 18) {
    int pages = (n + pageSize - 1) / pageSize;
    if (pages < 1) pages = 1;
    int page = 0;
    while (true) {
        ui::clearScreen();
        ui::banner();
        ui::center(5, title, C_LGREEN);
        ui::print(4, 7, header, C_LYELLOW);
        ui::print(4, 8, ui::repeat(LINE_H, 100), C_GRAY);
        if (n == 0) ui::print(4, 10, "(nothing here yet)", C_GRAY);
        for (int i = 0; i < pageSize; ++i) {
            int idx = page * pageSize + i;
            if (idx >= n) break;
            ui::print(4, 9 + i, lines[idx], i % 2 ? C_WHITE : C_LCYAN);
        }
        ui::print(4, 9 + pageSize + 1, "Page " + to_string(page + 1) + "/" + to_string(pages) + "    items: " + to_string(n), C_GRAY);
        ui::footer(hint + (pages > 1 ? "     Left/Right: page" : ""));
        int k = ui::readKey();
        if (k == K_LEFT) { if (page > 0) page--; }
        else if (k == K_RIGHT) { if (page < pages - 1) page++; }
        else if (k == K_UP || k == K_DOWN || k == K_NONE) {}
        else return k;
    }
}

// shows a table and lets the user type an id (Enter) -> returns it, or -1 on Esc
inline int pickId(const string& title, const string& header, const string* lines, int n, const string& label, long maxId) {
    while (true) {
        int k = pagedList(title, header, lines, n, "Enter: type an ID     Esc: cancel");
        if (k == K_ESC) return -1;
        if (k == K_ENTER) {
            long v;
            if (quickNumber(label, 1, maxId, v)) return (int)v;
        }
    }
}
