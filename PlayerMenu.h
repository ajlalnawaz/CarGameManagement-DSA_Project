#pragma once
// ============================================================================
//  PlayerMenu.h  -  everything a logged-in player can do
// ============================================================================
#include "Race.h"
#include "Forms.h"
using namespace std;

// ---- table builders (shared with the admin side) --------------------------------
inline string carHeader() {
    return ui::pad("ID", 5) + ui::pad("Model", 20) + ui::pad("Speed", 7) + ui::pad("Fuel", 7) + ui::pad("Durability", 12) + "Price";
}
inline string carLine(const CarModel& c) {
    return ui::pad(to_string(c.id), 5) + ui::pad(c.model, 20) + ui::pad(to_string(c.speed), 7) +
        ui::pad(to_string(c.fuel), 7) + ui::pad(to_string(c.durability), 12) + fmtMoney(c.price);
}
inline string trackHeader() {
    return ui::pad("ID", 5) + ui::pad("Track", 22) + ui::pad("Maze", 9) + ui::pad("Seed", 8) + "Reward";
}
inline string trackLine(const Track& t) {
    return ui::pad(to_string(t.id), 5) + ui::pad(t.name, 22) + ui::pad(to_string(t.size) + "x" + to_string(t.size), 9) +
        ui::pad(to_string(t.seed), 8) + fmtMoney(t.reward);
}

inline int pickTrack(Database& db) {
    while (true) {
        int n = db.tracks.size();
        Track* arr = new Track[n > 0 ? n : 1];
        db.tracks.toArray(arr);
        string* lines = new string[n > 0 ? n : 1];
        for (int i = 0; i < n; ++i) lines[i] = trackLine(arr[i]);
        int id = pickId("SELECT A TRACK", trackHeader(), lines, n, "Track ID", 99999);
        delete[] arr; delete[] lines;
        if (id < 0) return -1;
        if (db.tracks.find(id) != nullptr) return id;
        notice("No track with ID " + to_string(id), C_LRED);
    }
}

// ---- track leaderboard (merge sort over the race history) ------------------------
inline void trackLeaderboard(Database& db) {
    if (db.tracks.size() == 0) { ui::clearScreen(); ui::banner(); notice("There are no tracks yet", C_LRED); return; }
    int tid = pickTrack(db);
    if (tid < 0) return;
    Track* t = db.tracks.find(tid);
    string trackName = t->name;

    int cap = db.races.size() > 0 ? db.races.size() : 1, n = 0;
    ScoreEntry* arr = new ScoreEntry[cap];
    db.races.forEach([&](const RaceRecord& r) {
        if (r.trackId == tid && r.finished) {
            CarModel* m = db.cars.find(r.modelId);
            arr[n++] = ScoreEntry(db.playerName(r.playerId), r.time, m ? m->model : "(removed)");
        }
    });
    SortStats st;
    mergeSort(arr, n, st);
    string* lines = new string[n > 0 ? n : 1];
    for (int i = 0; i < n; ++i)
        lines[i] = ui::pad("#" + to_string(i + 1), 7) + ui::pad(arr[i].name, 20) + ui::pad(arr[i].difficulty, 20) + fmtSec(arr[i].time);
    while (true) {
        int k = pagedList("LEADERBOARD  -  " + trackName,
            ui::pad("Rank", 7) + ui::pad("Driver", 20) + ui::pad("Car", 20) + "Time",
            lines, n, "T: where would my time rank?     Esc: back     (merge sort: " + to_string(st.comparisons) + " comparisons)");
        if (k == K_ESC) break;
        if (k == 't' || k == 'T') {
            long secs;
            if (quickNumber("Your time in whole seconds", 1, 9999, secs)) {
                long long cmp = 0;
                int pos = lowerBoundRec(arr, 0, n, (double)secs, cmp);          // recursive binary search
                notice("A time of " + to_string(secs) + " s would rank #" + to_string(pos + 1) + " of " + to_string(n + 1) +
                    "  (binary search: " + to_string(cmp) + " comparisons)", C_LCYAN);
            }
        }
    }
    delete[] arr; delete[] lines;
}

// ---- garage -----------------------------------------------------------------------
// buys a car for the player; returns true on success (msg explains the result)
inline bool buyCar(Database& db, Player* p, const CarModel* m, string& msg) {
    if (!m) { msg = "No car with that ID"; return false; }
    if (p->ownedCount >= MAX_OWNED) { msg = "Your garage is full (" + to_string(MAX_OWNED) + " cars)"; return false; }
    if (p->indexOfModel(m->id) >= 0) { msg = "You already own a " + m->model; return false; }
    if (p->money < m->price) { msg = "Not enough money (need " + fmtMoney(m->price) + ")"; return false; }
    p->money -= m->price;
    OwnedCar oc; oc.modelId = m->id; oc.level = 0; oc.durability = m->durability;
    p->owned[p->ownedCount++] = oc;
    if (p->selected < 0) p->selected = p->ownedCount - 1;
    db.save();
    msg = "You bought a " + m->model + "!";
    return true;
}

// Showroom: browse the catalogue with Left/Right.  The cars are kept in a CIRCULAR
// linked list, so pressing Right on the last car wraps around to the first.
inline void showroom(Database& db, int pid) {
    int n = db.cars.size();
    if (n == 0) { ui::clearScreen(); ui::banner(); notice("The catalogue is empty", C_LRED); return; }
    CircularList<CarModel> ring;
    { CarModel* arr = new CarModel[n]; db.cars.toArray(arr); for (int i = 0; i < n; ++i) ring.add(arr[i]); delete[] arr; }
    int shown = 0;
    while (true) {
        Player* p = db.players.find(pid);
        if (!p) return;
        CarModel& c = ring.current();
        ui::clearScreen();
        ui::banner();
        ui::center(5, "S H O W R O O M     your money: " + fmtMoney(p->money), C_LGREEN);
        int w = 56, x = (ui::width() - w) / 2;
        ui::box(x, 8, w, 14, C_GRAY);
        ui::print(x + 4, 10, c.model, C_LYELLOW);
        ui::print(x + w - 16, 10, "car " + to_string(shown + 1) + " of " + to_string(n), C_GRAY);
        ui::print(x + 4, 12, "Speed      " + gauge(c.speed, 10, 20) + "  " + to_string(c.speed), C_WHITE);
        ui::print(x + 4, 13, "Fuel       " + gauge(c.fuel, 400, 20) + "  " + to_string(c.fuel), C_WHITE);
        ui::print(x + 4, 14, "Durability " + gauge(c.durability, 300, 20) + "  " + to_string(c.durability), C_WHITE);
        ui::print(x + 4, 16, "Price      " + fmtMoney(c.price), C_LGREEN);
        bool owned = p->indexOfModel(c.id) >= 0;
        ui::print(x + 4, 18, owned ? "You own this car" : (p->money >= c.price ? "You can afford it" : "Too expensive for now"), owned ? C_LCYAN : C_GRAY);
        ui::footer("Left/Right: browse (wraps around)     B: buy     Esc: back");
        int k = ui::readKey();
        if (k == K_ESC) return;
        else if (k == K_RIGHT) { ring.next(); shown = (shown + 1) % n; }
        else if (k == K_LEFT) { ring.previous(); shown = (shown + n - 1) % n; }
        else if (k == 'b' || k == 'B') {
            string msg;
            bool ok = buyCar(db, p, db.cars.find(c.id), msg);
            notice(msg, ok ? C_LGREEN : C_LRED);
        }
    }
}

inline void shopScreen(Database& db, int pid) {
    while (true) {
        Player* p = db.players.find(pid);
        if (!p) return;
        int n = db.cars.size();
        CarModel* arr = new CarModel[n > 0 ? n : 1];
        db.cars.toArray(arr);
        string* lines = new string[n > 0 ? n : 1];
        for (int i = 0; i < n; ++i) lines[i] = carLine(arr[i]);
        int k = pagedList("CAR SHOP   -   your money: " + fmtMoney(p->money), carHeader(), lines, n, "B: buy by ID     V: showroom     Esc: back");
        delete[] lines; delete[] arr;
        if (k == K_ESC) return;
        if (k == 'v' || k == 'V') showroom(db, pid);
        else if (k == 'b' || k == 'B') {
            long id;
            if (quickNumber("Car ID to buy", 1, 99999, id)) {
                string msg;
                bool ok = buyCar(db, p, db.cars.find((int)id), msg);
                notice(msg, ok ? C_LGREEN : C_LRED);
            }
        }
    }
}

inline void garageMenu(Database& db, int pid) {
    while (true) {
        Player* p = db.players.find(pid);
        if (!p) return;
        int n = p->ownedCount;
        string* lines = new string[n > 0 ? n : 1];
        for (int i = 0; i < n; ++i) {
            OwnedCar& oc = p->owned[i];
            CarModel* m = db.cars.find(oc.modelId);
            if (m == nullptr) { lines[i] = ui::pad(to_string(i + 1), 4) + "(model removed from catalogue)"; continue; }
            lines[i] = ui::pad(to_string(i + 1), 4) + ui::pad(i == p->selected ? "*" : "", 3) + ui::pad(m->model, 18) +
                ui::pad("Lv " + to_string(oc.level), 7) + ui::pad(to_string(effSpeed(*m, oc)), 7) + ui::pad(to_string(effFuel(*m, oc)), 7) +
                ui::pad(to_string(oc.durability) + "/" + to_string(m->durability), 10) +
                ui::pad(oc.level < MAX_LEVEL ? fmtMoney(upgradeCost(*m, oc)) : "MAX", 10) +
                ui::pad(fmtMoney(repairCost(*m, oc)), 10) + fmtMoney(sellValue(*m, oc));
        }
        int k = pagedList("GARAGE   -   money: " + fmtMoney(p->money) + "      (* = car used in races)",
            ui::pad("#", 4) + ui::pad("", 3) + ui::pad("Model", 18) + ui::pad("Level", 7) + ui::pad("Speed", 7) + ui::pad("Fuel", 7) +
            ui::pad("Health", 10) + ui::pad("Upgrade", 10) + ui::pad("Repair", 10) + "Sell",
            lines, n, "S: shop  C: choose  U: upgrade  R: repair  X: sell  Esc: back");
        delete[] lines;
        if (k == K_ESC) return;
        if (k == 's' || k == 'S') { shopScreen(db, pid); continue; }
        if (n == 0) continue;

        long idx;
        if (k == 'c' || k == 'C') {
            if (quickNumber("Car number to use", 1, n, idx)) { p->selected = (int)idx - 1; db.save(); }
        }
        else if (k == 'u' || k == 'U') {
            if (quickNumber("Car number to upgrade", 1, n, idx)) {
                OwnedCar& oc = p->owned[idx - 1];
                CarModel* m = db.cars.find(oc.modelId);
                if (!m) notice("That model no longer exists", C_LRED);
                else if (oc.level >= MAX_LEVEL) notice("Already at the maximum level", C_LRED);
                else if (p->money < upgradeCost(*m, oc)) notice("Not enough money (need " + fmtMoney(upgradeCost(*m, oc)) + ")", C_LRED);
                else {
                    p->money -= upgradeCost(*m, oc);
                    oc.level++;
                    db.save();
                    notice(m->model + " upgraded to level " + to_string(oc.level) + "  (+1 speed, +10 fuel)");
                }
            }
        }
        else if (k == 'r' || k == 'R') {
            if (quickNumber("Car number to repair", 1, n, idx)) {
                OwnedCar& oc = p->owned[idx - 1];
                CarModel* m = db.cars.find(oc.modelId);
                if (!m) notice("That model no longer exists", C_LRED);
                else if (repairCost(*m, oc) == 0) notice("This car is already in perfect shape", C_LRED);
                else if (p->money < repairCost(*m, oc)) notice("Not enough money (need " + fmtMoney(repairCost(*m, oc)) + ")", C_LRED);
                else { p->money -= repairCost(*m, oc); oc.durability = m->durability; db.save(); notice("Repaired!"); }
            }
        }
        else if (k == 'x' || k == 'X') {
            if (quickNumber("Car number to sell", 1, n, idx)) {
                OwnedCar& oc = p->owned[idx - 1];
                CarModel* m = db.cars.find(oc.modelId);
                int value = m ? sellValue(*m, oc) : 0;
                if (confirmYesNo("Sell for " + fmtMoney(value) + "?")) {
                    p->money += value;
                    for (int i = (int)idx - 1; i < p->ownedCount - 1; ++i) p->owned[i] = p->owned[i + 1];   // shift array left
                    p->ownedCount--;
                    if (p->selected == (int)idx - 1) p->selected = -1;
                    else if (p->selected > (int)idx - 1) p->selected--;
                    db.save();
                    notice("Sold for " + fmtMoney(value));
                }
            }
        }
    }
}

// ---- other player screens ------------------------------------------------------------
inline void raceMenu(Database& db, int pid) {
    string why = canRaceReason(db, pid);
    if (!why.empty()) { ui::clearScreen(); ui::banner(); notice(why, C_LRED); return; }
    if (db.tracks.size() == 0) { ui::clearScreen(); ui::banner(); notice("There are no tracks yet - ask the admin to add one", C_LRED); return; }
    int tid = pickTrack(db);
    if (tid < 0) return;
    string trackName = db.tracks.find(tid)->name;
    RaceOutcome o = doRace(db, pid, tid, true);
    showRaceOutcome(o, trackName);
}

inline void profileScreen(Database& db, int pid) {
    Player* p = db.players.find(pid);
    if (!p) return;
    ui::clearScreen();
    ui::banner();
    ui::center(6, "MY PROFILE", C_LGREEN);
    int w = 56, x = (ui::width() - w) / 2;
    ui::box(x, 8, w, 14, C_GRAY);
    int tx = x + 4, y = 10;
    ui::print(tx, y++, "Name       : " + p->display + "  (" + p->username + ", ID " + to_string(p->id) + ")", C_BWHITE);
    ui::print(tx, y++, "Money      : " + fmtMoney(p->money), C_LGREEN);
    y++;
    ui::print(tx, y++, "Races      : " + to_string(p->races), C_WHITE);
    ui::print(tx, y++, "Finishes   : " + to_string(p->finishes) + "   DNF: " + to_string(p->races - p->finishes), C_WHITE);
    ui::print(tx, y++, "Wins       : " + to_string(p->wins) + "   (track records + tournaments)", C_WHITE);
    ui::print(tx, y++, "Rating     : " + to_string(p->rating()), C_LCYAN);
    y++;
    string car = "none selected";
    if (p->selected >= 0 && p->selected < p->ownedCount) {
        CarModel* m = db.cars.find(p->owned[p->selected].modelId);
        car = m ? m->model + " (Lv " + to_string(p->owned[p->selected].level) + ")" : "(removed model)";
    }
    ui::print(tx, y++, "Active car : " + car, C_WHITE);
    ui::print(tx, y++, "Garage     : " + to_string(p->ownedCount) + " / " + to_string(MAX_OWNED) + " cars", C_WHITE);
    ui::waitForKey();
}

// newest race first: walk the doubly linked list BACKWARD from the tail
inline void historyScreen(Database& db, int pid) {
    int cap = db.races.size() > 0 ? db.races.size() : 1, n = 0;
    string* lines = new string[cap];
    for (DList<RaceRecord>::Node* nd = db.races.last(); nd != nullptr; nd = nd->prev) {
        const RaceRecord& r = nd->data;
        if (r.playerId != pid) continue;
        Track* t = db.tracks.find(r.trackId);
        CarModel* m = db.cars.find(r.modelId);
        lines[n++] = ui::pad(fmtDate(r.ts), 19) + ui::pad(t ? t->name : "(deleted)", 20) + ui::pad(m ? m->model : "(removed)", 18) +
            ui::pad(r.finished ? fmtSec(r.time) : "DNF", 12) + to_string(r.steps) + " steps";
    }
    pagedList("MY RACE HISTORY  (newest first)", ui::pad("Date", 19) + ui::pad("Track", 20) + ui::pad("Car", 18) + ui::pad("Time", 12) + "Moves",
        lines, n, "Esc: back");
    delete[] lines;
}

inline void changePasswordScreen(Database& db, int pid) {
    Player* p = db.players.find(pid);
    if (!p) return;
    Form f("CHANGE PASSWORD");
    string oldPw = f.password("Current password");
    if (hashPassword(oldPw) != p->passHash) { notice("Wrong password", C_LRED); return; }
    string a = f.password("New password");
    string b = f.password("Repeat new password");
    if (a.size() < 4) notice("Password must have at least 4 characters", C_LRED);
    else if (a != b) notice("The two passwords do not match", C_LRED);
    else { p->passHash = hashPassword(a); db.save(); notice("Password changed"); }
}

inline void playerMenu(Database& db, int pid) {
    const string items[7] = { "Race", "Garage & Shop", "My Profile", "Race History", "Track Leaderboards", "Change Password", "Logout" };
    int sel = 0;
    while (true) {
        Player* p = db.players.find(pid);
        if (!p) return;                                     // account was deleted by the admin
        sel = ui::menu("DRIVER MENU   -   " + p->display + "   " + fmtMoney(p->money), items, 7, sel);
        if (sel == 0) raceMenu(db, pid);
        else if (sel == 1) garageMenu(db, pid);
        else if (sel == 2) profileScreen(db, pid);
        else if (sel == 3) historyScreen(db, pid);
        else if (sel == 4) trackLeaderboard(db);
        else if (sel == 5) changePasswordScreen(db, pid);
        else return;                                        // Logout or Esc
    }
}
