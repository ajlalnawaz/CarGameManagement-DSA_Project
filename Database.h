#pragma once
// ============================================================================
//  Database.h  -  all data of the management system + persistence (file handling)
//
//   players / cars / tracks : AVL trees keyed by id   -> O(log n) find/insert/delete
//   usernames               : hash map  username -> player id (login in O(1))
//   races                   : doubly linked list (history, oldest -> newest)
//   undo                    : array stack of deleted records (admin "Undo")
// ============================================================================
#include <fstream>
#include <sstream>
#include <iomanip>
#include "Entities.h"
#include "AVLTree.h"
#include "HashMap.h"
#include "DList.h"
#include "Stack.h"
#include "Tree.h"
using namespace std;

struct UndoAction {
    int type;               // 0 none, 1 player, 2 car, 3 track
    Player player;
    CarModel car;
    Track track;
    UndoAction() : type(0) {}
};

class Database {
public:
    AVLTree<Player> players;
    AVLTree<CarModel> cars;
    AVLTree<Track> tracks;
    HashMap<int> usernames;                 // lower-case username -> player id
    DList<RaceRecord> races;
    ArrayStack<UndoAction> undo;
    unsigned long adminHash;
    int nextPlayerId, nextCarId, nextTrackId, nextRaceId;
    bool lastSaveOk;

    Database() : adminHash(hashPassword("admin123")), nextPlayerId(1), nextCarId(1),
        nextTrackId(1), nextRaceId(1), lastSaveOk(true) {}

    // ------------------------------------------------------------------ players
    int registerPlayer(const string& user, const string& pass, const string& display, string& err) {
        if (!validUsername(user)) { err = "Username: 3-15 letters, digits or _"; return -1; }
        if (pass.size() < 4) { err = "Password must have at least 4 characters"; return -1; }
        if (usernames.get(lowerCase(user)) != nullptr) { err = "That username is already taken"; return -1; }
        Player p;
        p.id = nextPlayerId++;
        p.username = user;
        p.passHash = hashPassword(pass);
        p.display = display.empty() ? user : display;
        players.insert(p);
        usernames.put(lowerCase(user), p.id);
        save();
        return p.id;
    }

    Player* authenticate(const string& user, const string& pass) {
        int* id = usernames.get(lowerCase(user));           // hash map: O(1)
        if (id == nullptr) return nullptr;
        Player* p = players.find(*id);                      // AVL: O(log n)
        if (p != nullptr && p->passHash == hashPassword(pass)) return p;
        return nullptr;
    }

    bool removePlayer(int id) {
        Player* p = players.find(id);
        if (p == nullptr) return false;
        UndoAction a; a.type = 1; a.player = *p;
        undo.push(a);
        usernames.remove(lowerCase(p->username));
        players.remove(id);
        save();
        return true;
    }

    // ------------------------------------------------------------------ cars / tracks
    int ownersOfModel(int modelId) const {
        int n = 0;
        players.forEach([&](const Player& p) { if (p.indexOfModel(modelId) >= 0) n++; });
        return n;
    }

    int addCar(CarModel c) { c.id = nextCarId++; cars.insert(c); save(); return c.id; }
    int addTrack(Track t) { t.id = nextTrackId++; tracks.insert(t); save(); return t.id; }

    bool removeCar(int id, string& err) {
        CarModel* c = cars.find(id);
        if (c == nullptr) { err = "No car with that ID"; return false; }
        int owners = ownersOfModel(id);
        if (owners > 0) { err = "Cannot delete: " + to_string(owners) + " player(s) own this car"; return false; }
        UndoAction a; a.type = 2; a.car = *c;
        undo.push(a);
        cars.remove(id);
        save();
        return true;
    }
    bool removeTrack(int id) {
        Track* t = tracks.find(id);
        if (t == nullptr) return false;
        UndoAction a; a.type = 3; a.track = *t;
        undo.push(a);
        tracks.remove(id);
        save();
        return true;
    }

    // restores the most recently deleted record
    bool undoLast(string& message) {
        UndoAction a;
        if (!undo.pop(a)) { message = "Nothing to undo"; return false; }
        if (a.type == 1) {
            players.insert(a.player);
            usernames.put(lowerCase(a.player.username), a.player.id);
            message = "Restored player " + a.player.display;
        }
        else if (a.type == 2) { cars.insert(a.car); message = "Restored car " + a.car.model; }
        else if (a.type == 3) { tracks.insert(a.track); message = "Restored track " + a.track.name; }
        save();
        return true;
    }

    // ------------------------------------------------------------------ races
    int logRace(int playerId, int modelId, int trackId, double time, int steps, bool finished) {
        RaceRecord r;
        r.id = nextRaceId++;
        r.playerId = playerId; r.modelId = modelId; r.trackId = trackId;
        r.time = time; r.steps = steps; r.finished = finished;
        r.ts = (long long)::time(nullptr);
        races.append(r);
        return r.id;
    }

    // Rank of a finishing time among earlier finishes on the same track (AVL order-statistic tree).
    int rankOnTrack(int trackId, double time, int& total, bool& isRecord) const {
        ScoreTree tree;
        races.forEach([&](const RaceRecord& r) {
            if (r.trackId == trackId && r.finished) tree.insert(ScoreEntry("", r.time, ""));
        });
        total = tree.size() + 1;
        int rank = tree.rankOf(time);
        isRecord = (rank == 1);
        return rank;
    }

    string playerName(int id) {
        Player* p = players.find(id);
        return p ? p->display : "(deleted)";
    }

    // ------------------------------------------------------------------ persistence
    static bool fileExists(const string& name) { ifstream f(name.c_str()); return f.good(); }

    void load() {
        bool hadCars = fileExists("cars.txt"), hadTracks = fileExists("tracks.txt");
        loadCars(); loadTracks(); loadPlayers(); loadRaces(); loadAdmin();
        if (!hadCars) seedCars();
        if (!hadTracks) seedTracks();
        if (!hadCars || !hadTracks) save();
    }

    void seedCars() {
        const char* names[5] = { "Rusty Hatch", "City Cruiser", "Street Racer", "Sport GT", "Turbo X" };
        int speed[5] = { 4, 5, 6, 8, 10 }, fuel[5] = { 120, 140, 160, 180, 220 };
        int dur[5] = { 100, 100, 120, 130, 150 }, price[5] = { 500, 900, 1500, 2800, 5000 };
        for (int i = 0; i < 5; ++i) {
            CarModel c; c.model = names[i]; c.speed = speed[i]; c.fuel = fuel[i]; c.durability = dur[i]; c.price = price[i];
            c.id = nextCarId++; cars.insert(c);
        }
    }
    void seedTracks() {
        const char* names[3] = { "Sunny Loop", "Canyon Run", "Midnight Maze" };
        int size[3] = { 5, 10, 15 }, seed[3] = { 101, 202, 303 }, reward[3] = { 150, 400, 900 };
        for (int i = 0; i < 3; ++i) {
            Track t; t.name = names[i]; t.size = size[i]; t.seed = seed[i]; t.reward = reward[i];
            t.id = nextTrackId++; tracks.insert(t);
        }
    }

    bool save() {
        bool ok = true;
        { ofstream f("cars.txt");
          if (!f) ok = false;
          else cars.forEach([&](const CarModel& c) {
              f << c.id << '|' << c.model << '|' << c.speed << '|' << c.fuel << '|' << c.durability << '|' << c.price << '\n'; }); }
        { ofstream f("tracks.txt");
          if (!f) ok = false;
          else tracks.forEach([&](const Track& t) {
              f << t.id << '|' << t.name << '|' << t.size << '|' << t.seed << '|' << t.reward << '\n'; }); }
        { ofstream f("players.txt");
          if (!f) ok = false;
          else players.forEach([&](const Player& p) {
              f << p.id << '|' << p.username << '|' << p.passHash << '|' << p.display << '|' << p.money << '|'
                << p.races << '|' << p.finishes << '|' << p.wins << '|' << p.selected << '|';
              if (p.ownedCount == 0) f << '-';
              for (int i = 0; i < p.ownedCount; ++i) {
                  if (i) f << ';';
                  f << p.owned[i].modelId << ':' << p.owned[i].level << ':' << p.owned[i].durability;
              }
              f << '\n'; }); }
        { ofstream f("races.txt");
          if (!f) ok = false;
          else { f << fixed << setprecision(4);
              races.forEach([&](const RaceRecord& r) {
                  f << r.id << '|' << r.playerId << '|' << r.modelId << '|' << r.trackId << '|' << r.time << '|'
                    << r.steps << '|' << (r.finished ? 1 : 0) << '|' << r.ts << '\n'; }); } }
        { ofstream f("admin.txt");
          if (!f) ok = false; else f << adminHash << '\n'; }
        lastSaveOk = ok;
        return ok;
    }

private:
    void loadCars() {
        ifstream f("cars.txt"); string line, a[6];
        while (getline(f, line)) {
            if (splitFields(line, '|', a, 6) < 6) continue;
            try {
                CarModel c; c.id = stoi(a[0]); c.model = a[1]; c.speed = stoi(a[2]);
                c.fuel = stoi(a[3]); c.durability = stoi(a[4]); c.price = stoi(a[5]);
                if (cars.insert(c) && c.id >= nextCarId) nextCarId = c.id + 1;
            } catch (...) {}
        }
    }
    void loadTracks() {
        ifstream f("tracks.txt"); string line, a[5];
        while (getline(f, line)) {
            if (splitFields(line, '|', a, 5) < 5) continue;
            try {
                Track t; t.id = stoi(a[0]); t.name = a[1]; t.size = stoi(a[2]); t.seed = stoi(a[3]); t.reward = stoi(a[4]);
                if (tracks.insert(t) && t.id >= nextTrackId) nextTrackId = t.id + 1;
            } catch (...) {}
        }
    }
    void loadPlayers() {
        ifstream f("players.txt"); string line, a[10];
        while (getline(f, line)) {
            if (splitFields(line, '|', a, 10) < 10) continue;
            try {
                Player p; p.id = stoi(a[0]); p.username = a[1]; p.passHash = stoul(a[2]); p.display = a[3];
                p.money = stol(a[4]); p.races = stoi(a[5]); p.finishes = stoi(a[6]); p.wins = stoi(a[7]);
                p.selected = stoi(a[8]);
                if (a[9] != "-") {
                    string cars_[MAX_OWNED], f3[3];
                    int n = splitFields(a[9], ';', cars_, MAX_OWNED);
                    for (int i = 0; i < n; ++i) {
                        if (splitFields(cars_[i], ':', f3, 3) < 3) continue;
                        p.owned[p.ownedCount].modelId = stoi(f3[0]);
                        p.owned[p.ownedCount].level = stoi(f3[1]);
                        p.owned[p.ownedCount].durability = stoi(f3[2]);
                        p.ownedCount++;
                    }
                }
                if (p.selected >= p.ownedCount) p.selected = -1;
                if (players.insert(p)) {
                    usernames.put(lowerCase(p.username), p.id);
                    if (p.id >= nextPlayerId) nextPlayerId = p.id + 1;
                }
            } catch (...) {}
        }
    }
    void loadRaces() {
        ifstream f("races.txt"); string line, a[8];
        while (getline(f, line)) {
            if (splitFields(line, '|', a, 8) < 8) continue;
            try {
                RaceRecord r; r.id = stoi(a[0]); r.playerId = stoi(a[1]); r.modelId = stoi(a[2]); r.trackId = stoi(a[3]);
                r.time = stod(a[4]); r.steps = stoi(a[5]); r.finished = (a[6] == "1"); r.ts = stoll(a[7]);
                races.append(r);
                if (r.id >= nextRaceId) nextRaceId = r.id + 1;
            } catch (...) {}
        }
    }
    void loadAdmin() {
        ifstream f("admin.txt"); string line;
        if (getline(f, line)) { try { adminHash = stoul(line); } catch (...) {} }
    }
};
