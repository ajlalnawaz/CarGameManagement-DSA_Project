#pragma once
// ============================================================================
//  AdminMenu.h  -  management side of the system
//    players / cars / tracks : create, read, update, delete (+ search, sort)
//    reports                 : statistics gathered from every data structure
//    tournament              : players are seeded with a min-heap and race in turn
//    undo                    : array stack restores the last deleted record
// ============================================================================
#include <sstream>
#include <cmath>
#include "PlayerMenu.h"
#include "Heap.h"
using namespace std;

// ---- row types used for sorting ------------------------------------------------------
struct PRow {
    const Player* p;
    int mode;           // 0 id, 1 name, 2 money (high first), 3 wins (high first)
    PRow() : p(nullptr), mode(0) {}
    bool operator<(const PRow& o) const {
        switch (mode) {
        case 1: return lowerCase(p->display) < lowerCase(o.p->display);
        case 2: return p->money > o.p->money;
        case 3: return p->wins > o.p->wins;
        default: return p->id < o.p->id;
        }
    }
};

struct ReportRow {
    string label;
    double key;
    string extra;
    ReportRow() : label(""), key(0), extra("") {}
    bool operator<(const ReportRow& o) const { return key > o.key; }      // biggest first
};

inline string playerHeader() {
    return ui::pad("ID", 5) + ui::pad("Username", 17) + ui::pad("Name", 18) + ui::pad("Money", 11) +
        ui::pad("Races", 7) + ui::pad("Wins", 6) + ui::pad("Rating", 8) + "Cars";
}
inline string playerLine(const Player& p) {
    return ui::pad(to_string(p.id), 5) + ui::pad(p.username, 17) + ui::pad(p.display, 18) + ui::pad(fmtMoney(p.money), 11) +
        ui::pad(to_string(p.races), 7) + ui::pad(to_string(p.wins), 6) + ui::pad(to_string(p.rating()), 8) + to_string(p.ownedCount);
}

// ============================================================================
//  PLAYERS
// ============================================================================
inline void searchPlayers(Database& db, Player* all, int n) {
    Form f("SEARCH PLAYERS");
    ui::print(10, 7, "Type an ID, an exact username, or part of a name", C_GRAY);
    string q = f.text("Search", 20);
    if (q.empty()) return;

    string* lines = new string[n + 1];
    int found = 0;
    string method;
    bool numeric = true;
    for (size_t i = 0; i < q.size(); ++i) if (q[i] < '0' || q[i] > '9') numeric = false;

    if (numeric) {
        Player* p = db.players.find(atoi(q.c_str()));                 // AVL search  O(log n)
        method = "AVL tree search by ID - O(log n), tree height " + to_string(db.players.height());
        if (p) lines[found++] = playerLine(*p);
    }
    else {
        int* id = db.usernames.get(lowerCase(q));                      // hash map     O(1)
        if (id) {
            Player* p = db.players.find(*id);
            method = "Hash map lookup by username - O(1)";
            if (p) lines[found++] = playerLine(*p);
        }
        else {                                                         // linear scan  O(n)
            method = "Linear scan of display names - O(n)";
            string needle = lowerCase(q);
            for (int i = 0; i < n; ++i)
                if (lowerCase(all[i].display).find(needle) != string::npos) lines[found++] = playerLine(all[i]);
        }
    }
    pagedList("SEARCH RESULTS", playerHeader(), lines, found, method + "     Esc: back");
    delete[] lines;
}

inline void managePlayers(Database& db) {
    int sortMode = 0, sortAlgo = 0;
    const string sortNames[4] = { "ID", "name", "money", "wins" };
    const string algoNames[3] = { "merge sort", "insertion sort", "bubble sort" };
    while (true) {
        int n = db.players.size();
        Player* arr = new Player[n > 0 ? n : 1];
        db.players.toArray(arr);
        PRow* rows = new PRow[n > 0 ? n : 1];
        for (int i = 0; i < n; ++i) { rows[i].p = &arr[i]; rows[i].mode = sortMode; }
        SortStats st;
        if (sortAlgo == 0) mergeSort(rows, n, st);
        else if (sortAlgo == 1) insertionSort(rows, n, st);
        else bubbleSort(rows, n, st);
        string* lines = new string[n > 0 ? n : 1];
        for (int i = 0; i < n; ++i) lines[i] = playerLine(*rows[i].p);

        int k = pagedList("MANAGE PLAYERS   (by " + sortNames[sortMode] + ", " + algoNames[sortAlgo] + ": " + to_string(st.comparisons) + " comparisons)",
            playerHeader(), lines, n, "A add  E edit  D delete  S search  P password  M algorithm  1-4 sort by  Esc back");
        delete[] lines; delete[] rows;
        long id;

        if (k == K_ESC) { delete[] arr; return; }
        else if (k >= '1' && k <= '4') sortMode = k - '1';
        else if (k == 'm' || k == 'M') sortAlgo = (sortAlgo + 1) % 3;
        else if (k == 'a' || k == 'A') {
            Form f("ADD PLAYER");
            string user = f.text("Username", 15);
            string disp = f.text("Display name", 18);
            string pass = f.password("Password");
            long money = 1000;
            f.number("Starting money", 0, 1000000, money, true);
            string err;
            int newId = db.registerPlayer(user, pass, disp, err);
            if (newId < 0) notice(err, C_LRED);
            else { db.players.find(newId)->money = money; db.save(); notice("Player created with ID " + to_string(newId)); }
        }
        else if (k == 'e' || k == 'E') {
            if (quickNumber("Player ID to edit", 1, 99999, id)) {
                Player* p = db.players.find((int)id);
                if (!p) notice("No player with that ID", C_LRED);
                else {
                    Form f("EDIT PLAYER " + p->username);
                    string disp = f.text("Display name", 18, p->display);
                    long money = p->money;
                    f.number("Money", 0, 1000000, money, true);
                    long carId = 0;
                    f.number("Give car (car ID, 0 = none)", 0, 99999, carId, true);
                    if (!disp.empty()) p->display = disp;
                    p->money = money;
                    if (carId > 0) {
                        CarModel* m = db.cars.find((int)carId);
                        if (!m) notice("No car with that ID - nothing granted", C_LRED);
                        else if (p->ownedCount >= MAX_OWNED || p->indexOfModel(m->id) >= 0) notice("Garage full or car already owned", C_LRED);
                        else {
                            OwnedCar oc; oc.modelId = m->id; oc.durability = m->durability;
                            p->owned[p->ownedCount++] = oc;
                            if (p->selected < 0) p->selected = p->ownedCount - 1;
                        }
                    }
                    db.save();
                    notice("Player updated");
                }
            }
        }
        else if (k == 'd' || k == 'D') {
            if (quickNumber("Player ID to delete", 1, 99999, id)) {
                Player* p = db.players.find((int)id);
                if (!p) notice("No player with that ID", C_LRED);
                else if (confirmYesNo("Delete " + p->display + "?")) { db.removePlayer((int)id); notice("Deleted (Admin > Undo can restore it)"); }
            }
        }
        else if (k == 'p' || k == 'P') {
            if (quickNumber("Player ID", 1, 99999, id)) {
                Player* p = db.players.find((int)id);
                if (!p) notice("No player with that ID", C_LRED);
                else {
                    Form f("RESET PASSWORD  -  " + p->username);
                    string pw = f.password("New password");
                    if (pw.size() < 4) notice("Password must have at least 4 characters", C_LRED);
                    else { p->passHash = hashPassword(pw); db.save(); notice("Password reset"); }
                }
            }
        }
        else if (k == 's' || k == 'S') searchPlayers(db, arr, n);
        delete[] arr;
    }
}

// ============================================================================
//  CARS
// ============================================================================
inline void manageCars(Database& db) {
    while (true) {
        int n = db.cars.size();
        CarModel* arr = new CarModel[n > 0 ? n : 1];
        db.cars.toArray(arr);
        string* lines = new string[n > 0 ? n : 1];
        for (int i = 0; i < n; ++i) lines[i] = carLine(arr[i]) + "     owners: " + to_string(db.ownersOfModel(arr[i].id));
        int k = pagedList("MANAGE CAR CATALOGUE", carHeader(), lines, n, "A add     E edit     D delete     Esc back");
        delete[] lines; delete[] arr;
        long id;

        if (k == K_ESC) return;
        else if (k == 'a' || k == 'A') {
            Form f("ADD CAR");
            CarModel c;
            c.model = f.text("Model name", 18);
            long speed = 5, fuel = 100, dur = 100, price = 500;
            if (c.model.empty() || !f.number("Speed", 1, 10, speed) || !f.number("Fuel (moves)", 50, 400, fuel) ||
                !f.number("Durability (HP)", 50, 300, dur) || !f.number("Price", 100, 50000, price)) { notice("Cancelled", C_GRAY); continue; }
            c.speed = (int)speed; c.fuel = (int)fuel; c.durability = (int)dur; c.price = (int)price;
            notice("Car added with ID " + to_string(db.addCar(c)));
        }
        else if (k == 'e' || k == 'E') {
            if (quickNumber("Car ID to edit", 1, 99999, id)) {
                CarModel* c = db.cars.find((int)id);
                if (!c) { notice("No car with that ID", C_LRED); continue; }
                Form f("EDIT CAR  -  " + c->model);
                string name = f.text("Model name", 18, c->model);
                long speed = c->speed, fuel = c->fuel, dur = c->durability, price = c->price;
                f.number("Speed", 1, 10, speed, true); f.number("Fuel (moves)", 50, 400, fuel, true);
                f.number("Durability (HP)", 50, 300, dur, true); f.number("Price", 100, 50000, price, true);
                if (!name.empty()) c->model = name;
                c->speed = (int)speed; c->fuel = (int)fuel; c->durability = (int)dur; c->price = (int)price;
                db.save();
                notice("Car updated");
            }
        }
        else if (k == 'd' || k == 'D') {
            if (quickNumber("Car ID to delete", 1, 99999, id)) {
                string err;
                CarModel* c = db.cars.find((int)id);
                if (c && !confirmYesNo("Delete " + c->model + "?")) continue;
                if (db.removeCar((int)id, err)) notice("Deleted (Admin > Undo can restore it)");
                else notice(err, C_LRED);
            }
        }
    }
}

// ============================================================================
//  TRACKS
// ============================================================================
inline void manageTracks(Database& db) {
    while (true) {
        int n = db.tracks.size();
        Track* arr = new Track[n > 0 ? n : 1];
        db.tracks.toArray(arr);
        string* lines = new string[n > 0 ? n : 1];
        for (int i = 0; i < n; ++i) lines[i] = trackLine(arr[i]);
        int k = pagedList("MANAGE TRACKS", trackHeader(), lines, n, "A add     E edit name/reward     D delete     Esc back");
        delete[] lines; delete[] arr;
        long id;

        if (k == K_ESC) return;
        else if (k == 'a' || k == 'A') {
            Form f("ADD TRACK");
            Track t;
            t.name = f.text("Track name", 20);
            long size = 5, seed = 0, reward = 100;
            if (t.name.empty() || !f.number("Maze size", 5, 15, size) || !f.number("Reward", 50, 20000, reward)) { notice("Cancelled", C_GRAY); continue; }
            f.number("Seed (Enter = random)", 1, 99999, seed, true);
            if (seed == 0) seed = 1 + (long)(::time(nullptr) % 99999);
            t.size = (int)size; t.seed = (int)seed; t.reward = (int)reward;
            notice("Track added with ID " + to_string(db.addTrack(t)));
        }
        else if (k == 'e' || k == 'E') {
            if (quickNumber("Track ID to edit", 1, 99999, id)) {
                Track* t = db.tracks.find((int)id);
                if (!t) { notice("No track with that ID", C_LRED); continue; }
                Form f("EDIT TRACK  -  " + t->name);
                ui::print(10, 7, "(size and seed stay fixed so existing times remain valid)", C_GRAY);
                string name = f.text("Track name", 20, t->name);
                long reward = t->reward;
                f.number("Reward", 50, 20000, reward, true);
                if (!name.empty()) t->name = name;
                t->reward = (int)reward;
                db.save();
                notice("Track updated");
            }
        }
        else if (k == 'd' || k == 'D') {
            if (quickNumber("Track ID to delete", 1, 99999, id)) {
                Track* t = db.tracks.find((int)id);
                if (!t) notice("No track with that ID", C_LRED);
                else if (confirmYesNo("Delete " + t->name + "?")) { db.removeTrack((int)id); notice("Deleted (Admin > Undo can restore it)"); }
            }
        }
    }
}

// ============================================================================
//  REPORTS
// ============================================================================
struct TrackStat {
    int races, finishes;
    double best, sum;
    int bestPlayer;
    TrackStat() : races(0), finishes(0), best(0), sum(0), bestPlayer(0) {}
};

inline void showRows(const string& title, const string& header, ReportRow* rows, int n, const string& note) {
    SortStats st;
    mergeSort(rows, n, st);                                    // biggest first
    string* lines = new string[n > 0 ? n : 1];
    for (int i = 0; i < n; ++i) lines[i] = ui::pad("#" + to_string(i + 1), 6) + ui::pad(rows[i].label, 22) + ui::pad(to_string((long long)rows[i].key), 12) + rows[i].extra;
    pagedList(title, header, lines, n, "Esc: back     " + note);
    delete[] lines;
}

inline void reportsMenu(Database& db) {
    const string items[7] = { "System overview", "Top players (wins)", "Richest players", "Car popularity", "Track statistics", "Most active players", "Back" };
    int sel = 0;
    while (true) {
        sel = ui::menu("REPORTS", items, 7, sel);
        if (sel < 0 || sel == 6) return;
        int np = db.players.size();
        Player* parr = new Player[np > 0 ? np : 1];
        db.players.toArray(parr);

        if (sel == 0) {
            ui::clearScreen(); ui::banner(); ui::center(5, "SYSTEM OVERVIEW", C_LGREEN);
            long long money = 0; int cars = 0;
            for (int i = 0; i < np; ++i) { money += parr[i].money; cars += parr[i].ownedCount; }
            int finished = 0;
            db.races.forEach([&](const RaceRecord& r) { if (r.finished) finished++; });
            int y = 8, x = 10;
            ui::print(x, y++, "Players         : " + to_string(np) + "   (AVL tree height " + to_string(db.players.height()) + ")", C_WHITE);
            ui::print(x, y++, "Car models      : " + to_string(db.cars.size()) + "   (AVL tree height " + to_string(db.cars.height()) + ")", C_WHITE);
            ui::print(x, y++, "Tracks          : " + to_string(db.tracks.size()) + "   (AVL tree height " + to_string(db.tracks.height()) + ")", C_WHITE);
            ui::print(x, y++, "Cars owned      : " + to_string(cars), C_WHITE);
            ui::print(x, y++, "Money in game   : " + fmtMoney((long)money), C_LGREEN);
            y++;
            ui::print(x, y++, "Races logged    : " + to_string(db.races.size()) + "   (finished " + to_string(finished) + ", DNF " + to_string(db.races.size() - finished) + ")", C_WHITE);
            ui::print(x, y++, "Login hash map  : " + to_string(db.usernames.size()) + " keys, " + to_string(db.usernames.bucketCount()) + " buckets, longest chain " + to_string(db.usernames.longestChain()), C_WHITE);
            ui::print(x, y++, "Undo stack      : " + to_string(db.undo.size()) + " deleted record(s) can be restored", C_WHITE);
            y++;
            ui::print(x, y++, "A balanced tree of " + to_string(np) + " players needs height about " + to_string((int)(np > 0 ? 1 + (int)(log((double)np) / log(2.0)) : 0)) + " at best.", C_GRAY);
            ui::waitForKey();
        }
        else if (sel == 1 || sel == 2 || sel == 5) {
            ReportRow* rows = new ReportRow[np > 0 ? np : 1];
            for (int i = 0; i < np; ++i) {
                rows[i].label = parr[i].display;
                if (sel == 1) { rows[i].key = parr[i].wins; rows[i].extra = to_string(parr[i].finishes) + " finishes / " + to_string(parr[i].races) + " races"; }
                else if (sel == 2) { rows[i].key = (double)parr[i].money; rows[i].extra = "(dollars)  cars: " + to_string(parr[i].ownedCount); }
                else { rows[i].key = parr[i].races; rows[i].extra = "wins: " + to_string(parr[i].wins); }
            }
            showRows(items[sel] == "Top players (wins)" ? "TOP PLAYERS BY WINS" : (sel == 2 ? "RICHEST PLAYERS" : "MOST ACTIVE PLAYERS"),
                ui::pad("Rank", 6) + ui::pad("Player", 22) + ui::pad("Value", 12) + "Details", rows, np, "merge sort, descending");
            delete[] rows;
        }
        else if (sel == 3) {
            HashMap<int> owners;                                     // model id -> number of owners
            for (int i = 0; i < np; ++i)
                for (int c = 0; c < parr[i].ownedCount; ++c) {
                    string key = to_string(parr[i].owned[c].modelId);
                    int* cnt = owners.get(key);
                    if (cnt) (*cnt)++; else owners.put(key, 1);
                }
            int nc = db.cars.size();
            CarModel* carr = new CarModel[nc > 0 ? nc : 1];
            db.cars.toArray(carr);
            ReportRow* rows = new ReportRow[nc > 0 ? nc : 1];
            for (int i = 0; i < nc; ++i) {
                int* cnt = owners.get(to_string(carr[i].id));
                rows[i].label = carr[i].model;
                rows[i].key = cnt ? *cnt : 0;
                rows[i].extra = "owner(s)   price " + fmtMoney(carr[i].price);
            }
            showRows("CAR POPULARITY", ui::pad("Rank", 6) + ui::pad("Car", 22) + ui::pad("Owners", 12) + "Details", rows, nc, "counted with a hash map");
            delete[] rows; delete[] carr;
        }
        else if (sel == 4) {
            HashMap<TrackStat> stats;
            db.races.forEach([&](const RaceRecord& r) {
                string key = to_string(r.trackId);
                TrackStat* ts = stats.get(key);
                if (!ts) { stats.put(key, TrackStat()); ts = stats.get(key); }
                ts->races++;
                if (r.finished) {
                    ts->finishes++; ts->sum += r.time;
                    if (ts->finishes == 1 || r.time < ts->best) { ts->best = r.time; ts->bestPlayer = r.playerId; }
                }
            });
            int nt = db.tracks.size();
            Track* tarr = new Track[nt > 0 ? nt : 1];
            db.tracks.toArray(tarr);
            string* lines = new string[nt > 0 ? nt : 1];
            for (int i = 0; i < nt; ++i) {
                TrackStat* ts = stats.get(to_string(tarr[i].id));
                string rest = "no races yet";
                if (ts) rest = to_string(ts->races) + " races, " + to_string(ts->finishes) + " finished" +
                    (ts->finishes ? ", best " + fmtSec(ts->best) + " by " + db.playerName(ts->bestPlayer) + ", average " + fmtSec(ts->sum / ts->finishes) : "");
                lines[i] = ui::pad(tarr[i].name, 20) + rest;
            }
            pagedList("TRACK STATISTICS", ui::pad("Track", 20) + "Summary", lines, nt, "Esc: back     (one pass over the race history list)");
            delete[] lines; delete[] tarr;
        }
        delete[] parr;
    }
}

// ============================================================================
//  TOURNAMENT   (min-heap seeding, queue of racers, merge-sorted results)
// ============================================================================
struct Seed {
    int playerId, rating;
    Seed() : playerId(0), rating(0) {}
    bool operator<(const Seed& o) const { return rating != o.rating ? rating < o.rating : playerId < o.playerId; }
};
struct TEntry {
    int playerId;
    double time;
    bool finished;
    string name, car;
    TEntry() : playerId(0), time(0), finished(false), name(""), car("") {}
    bool operator<(const TEntry& o) const { if (finished != o.finished) return finished; return time < o.time; }
};

inline void runTournament(Database& db) {
    if (db.tracks.size() == 0) { ui::clearScreen(); ui::banner(); notice("There are no tracks yet", C_LRED); return; }
    int tid = pickTrack(db);
    if (tid < 0) return;
    Track track = *db.tracks.find(tid);

    Form f("TOURNAMENT   -   " + track.name);
    ui::print(10, 7, "Enter player IDs separated by spaces, or leave blank for everyone who can race.", C_GRAY);
    string line = f.text("Player IDs", 60);

    int np = db.players.size();
    Player* all = new Player[np > 0 ? np : 1];
    db.players.toArray(all);
    MinHeap<Seed> heap;                                          // lowest rating first, top seed races last
    int enrolled = 0;
    if (line.empty()) {
        for (int i = 0; i < np; ++i)
            if (canRaceReason(db, all[i].id).empty()) { Seed s; s.playerId = all[i].id; s.rating = all[i].rating(); heap.push(s); enrolled++; }
    }
    else {
        istringstream in(line);
        int id;
        while (in >> id) {
            Player* p = db.players.find(id);
            if (p && canRaceReason(db, id).empty()) { Seed s; s.playerId = id; s.rating = p->rating(); heap.push(s); enrolled++; }
        }
    }
    delete[] all;
    if (enrolled < 2) { notice("A tournament needs at least 2 players who are ready to race", C_LRED); return; }

    int* order = new int[enrolled];
    string* lines = new string[enrolled];
    for (int i = 0; i < enrolled; ++i) {
        Seed s; heap.pop(s);                                     // O(log n) each
        order[i] = s.playerId;
        lines[i] = ui::pad("Race " + to_string(i + 1), 9) + ui::pad(db.playerName(s.playerId), 22) + "rating " + to_string(s.rating);
    }
    int key = pagedList("RACE ORDER (seeded by rating with a min-heap)", ui::pad("Slot", 9) + ui::pad("Driver", 22) + "Seed", lines, enrolled,
        "Any key: start the tournament     Esc: cancel");
    delete[] lines;
    if (key == K_ESC) { delete[] order; return; }

    TEntry* results = new TEntry[enrolled];
    for (int i = 0; i < enrolled; ++i) {
        ui::clearScreen(); ui::banner();
        Player* p = db.players.find(order[i]);
        ui::center(10, "Race " + to_string(i + 1) + " of " + to_string(enrolled), C_LGREEN);
        ui::center(12, "Next driver: " + (p ? p->display : string("?")), C_LYELLOW);
        ui::waitForKey("Hand over the keyboard, then press any key...");
        RaceOutcome o = doRace(db, order[i], tid, false);
        results[i].playerId = order[i];
        results[i].name = db.playerName(order[i]);
        results[i].car = o.modelName;
        results[i].finished = o.ok && o.r.finished;
        results[i].time = o.r.time;
    }
    SortStats st;
    mergeSort(results, enrolled, st);

    string* out = new string[enrolled];
    for (int i = 0; i < enrolled; ++i) {
        long prize = 0;
        if (results[i].finished) {
            if (i == 0) prize = track.reward * 3L; else if (i == 1) prize = track.reward * 2L; else if (i == 2) prize = track.reward;
            Player* p = db.players.find(results[i].playerId);
            if (p) { p->money += prize; if (i == 0) p->wins++; }
        }
        out[i] = ui::pad("#" + to_string(i + 1), 6) + ui::pad(results[i].name, 20) + ui::pad(results[i].car, 18) +
            ui::pad(results[i].finished ? fmtSec(results[i].time) : "DNF", 12) + (prize ? fmtMoney(prize) : "");
    }
    db.save();
    pagedList("TOURNAMENT RESULTS  -  " + track.name, ui::pad("Place", 6) + ui::pad("Driver", 20) + ui::pad("Car", 18) + ui::pad("Time", 12) + "Prize",
        out, enrolled, "Esc: back     (prizes: 3x / 2x / 1x track reward)");
    delete[] out; delete[] results; delete[] order;
}

// ============================================================================
//  ADMIN MENU
// ============================================================================
inline void adminMenu(Database& db) {
    const string items[8] = { "Manage Players", "Manage Cars", "Manage Tracks", "Reports", "Run Tournament",
        "Undo Last Delete", "Change Admin Password", "Logout" };
    int sel = 0;
    while (true) {
        sel = ui::menu("ADMIN PANEL", items, 8, sel);
        if (sel == 0) managePlayers(db);
        else if (sel == 1) manageCars(db);
        else if (sel == 2) manageTracks(db);
        else if (sel == 3) reportsMenu(db);
        else if (sel == 4) runTournament(db);
        else if (sel == 5) { string msg; bool ok = db.undoLast(msg); ui::clearScreen(); ui::banner(); notice(msg, ok ? C_LGREEN : C_LRED); }
        else if (sel == 6) {
            Form f("CHANGE ADMIN PASSWORD");
            string oldPw = f.password("Current password");
            if (hashPassword(oldPw) != db.adminHash) { notice("Wrong password", C_LRED); continue; }
            string a = f.password("New password");
            string b = f.password("Repeat new password");
            if (a.size() < 4) notice("Password must have at least 4 characters", C_LRED);
            else if (a != b) notice("The two passwords do not match", C_LRED);
            else { db.adminHash = hashPassword(a); db.save(); notice("Admin password changed"); }
        }
        else return;
    }
}
