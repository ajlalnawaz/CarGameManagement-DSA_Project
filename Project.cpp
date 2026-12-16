// ============================================================================
//  2D CAR GAME MANAGEMENT SYSTEM   (multi-user)
//
//  Roles:   Admin   - manages players, cars, tracks, tournaments, reports
//           Player  - registers, buys & upgrades cars, races, tracks history
//
//    Track graph / race ..... TrackGraph.h, Race.h      AVL tree ........... AVLTree.h
//    Hash map (login) ....... HashMap.h             Min-heap ........... Heap.h
//    Linked lists ........... LinkedList.h, DList.h Stacks & queues .... Stack.h, Queue.h
//    Sorting & searching .... Sorting.h             AVL ranking tree .... Tree.h
//    File handling .......... Database.h            Console UI ......... UI.h, Forms.h
//    Player screens ......... PlayerMenu.h          Admin screens ...... AdminMenu.h
// ============================================================================
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>

#include "AdminMenu.h"

using namespace std;

static void splashScreen() {
    ui::clearScreen();
    ui::banner();
    ui::center(8, "Race through the maze, manage your garage, climb the leaderboards.", C_WHITE);
    ui::center(14, "Loading data...", C_LGREEN);
    int barW = 30, x = (ui::width() - barW) / 2;
    ui::print(x, 16, string(barW, (char)177), C_GRAY);
    ui::setColor(C_LCYAN);
    ui::gotoxy(x, 16);
    for (int i = 0; i < barW; ++i) { cout << (char)219; Sleep(30); }
    ui::waitForKey("Press any key to start");
}

static void loginScreen(Database& db) {
    for (int attempt = 0; attempt < 3; ++attempt) {
        Form f("PLAYER LOGIN");
        string user = f.text("Username", 15);
        if (user.empty()) return;
        string pass = f.password("Password");
        Player* p = db.authenticate(user, pass);
        if (p != nullptr) { playerMenu(db, p->id); return; }
        notice("Wrong username or password (" + to_string(2 - attempt) + " attempt(s) left)", C_LRED);
    }
}

static void registerScreen(Database& db) {
    Form f("CREATE A NEW ACCOUNT");
    string user = f.text("Username (3-15 letters/digits)", 15);
    if (user.empty()) return;
    string disp = f.text("Display name (optional)", 18);
    string pass = f.password("Password (min 4)");
    string again = f.password("Repeat password");
    if (pass != again) { notice("The passwords do not match", C_LRED); return; }
    string err;
    int id = db.registerPlayer(user, pass, disp, err);
    if (id < 0) notice(err, C_LRED);
    else notice("Account created! You start with $1,000 - visit the Garage & Shop to buy a car.");
}

static void adminLogin(Database& db) {
    for (int attempt = 0; attempt < 3; ++attempt) {
        Form f("ADMIN LOGIN");
        ui::print(10, 7, "(default password on first run: admin123)", C_GRAY);
        string pass = f.password("Admin password");
        if (pass.empty()) return;
        if (hashPassword(pass) == db.adminHash) { adminMenu(db); return; }
        notice("Wrong password", C_LRED);
    }
}

int main() {
    srand((unsigned)time(nullptr));
    ui::init();
    ui::bannerTitle() = "2 D   C A R   G A M E   M A N A G E M E N T";

    Database db;
    db.load();
    splashScreen();

    const string items[5] = { "Player Login", "Create Account", "Admin Login", "Track Leaderboards", "Exit" };
    int sel = 0;
    while (true) {
        sel = ui::menu("WELCOME", items, 5, sel);
        if (sel == 0) loginScreen(db);
        else if (sel == 1) registerScreen(db);
        else if (sel == 2) adminLogin(db);
        else if (sel == 3) trackLeaderboard(db);
        else break;
    }

    db.save();
    ui::clearScreen();
    ui::banner();
    ui::center(8, "All data saved. See you on the track!", C_LGREEN);
    ui::gotoxy(0, 12);
    ui::setColor(C_WHITE);
    ui::showCursor(true);
    return 0;
}
