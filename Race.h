#pragma once
// ============================================================================
//  Race.h  -  the racing engine.  A track is a maze generated from the track's
//  seed, and the car's stats change how the race plays:
//     speed       -> final time is multiplied by 12 / (6 + speed)
//     fuel        -> every move uses 1 fuel; power-ups give a little back
//     durability  -> every obstacle costs 15 HP; at 0 HP the car is wrecked
// ============================================================================
#include <string>
#include <chrono>
#include "UI.h"
#include "TrackGraph.h"
#include "LinkedList.h"
#include "Queue.h"
#include "Database.h"
using namespace std;

const int MAZE_X = 2;
const int MAZE_Y = 5;
const int HUD_W = 44;

struct RaceResult {
    bool finished;
    string reason;          // why it ended when not finished
    double time;            // final time (penalties + car speed applied)
    int steps, optimal, obstacles, powerups, durabilityLost, fuelUsed;
    RaceResult() : finished(false), reason(""), time(0), steps(0), optimal(0), obstacles(0),
        powerups(0), durabilityLost(0), fuelUsed(0) {}
};

inline void raceLog(ArrayQueue<string>& log, const string& msg) {
    if (log.isFull()) { string dropped; log.dequeue(dropped); }
    log.enqueue(msg);
}

inline void drawRaceLog(int hx, const ArrayQueue<string>& log) {
    for (int i = 0; i < 4; ++i) {
        string s = (i < log.size()) ? "- " + log.at(log.size() - 1 - i) : "";
        ui::print(hx, 26 + i, ui::pad(s, HUD_W), i == 0 ? C_LGREEN : C_GRAY);
    }
}

inline RaceResult runRace(const Player& player, const OwnedCar& car, const CarModel& model, const Track& track) {
    RaceResult res;
    ui::clearScreen();
    ui::banner();
    ui::center(10, "Preparing " + track.name + "...", C_LGREEN);

    srand((unsigned)track.seed);                              // same seed -> same maze every time
    Graph* g = Graph::createSolvable(track.size, track.size);
    srand((unsigned)::time(nullptr));
    res.optimal = g->shortestPathSteps();

    double mult = timeMultiplier(model, car);
    int fuelCap = effFuel(model, car);
    int fuel = fuelCap;
    int hpMax = model.durability;
    int hp = car.durability < hpMax ? car.durability : hpMax;
    int hpStart = hp;
    int hx = MAZE_X + g->drawnWidth() + 6;

    ui::clearScreen();
    ui::banner();
    g->printGraph(MAZE_X, MAZE_Y);
    ui::print(hx, 5, ui::pad("Driver : " + player.display, HUD_W), C_BWHITE);
    ui::print(hx, 6, ui::pad("Track  : " + track.name + " (" + to_string(track.size) + "x" + to_string(track.size) + ")", HUD_W), C_BWHITE);
    ui::print(hx, 7, ui::pad("Car    : " + model.model + "  Lv" + to_string(car.level), HUD_W), C_BWHITE);
    ui::print(hx, 11, ui::pad("Speed  : " + to_string(effSpeed(model, car)) + "   (time x" + fmtSec(mult).substr(0, 4) + ")", HUD_W), C_WHITE);
    ui::print(hx, 18, "LEGEND", C_LYELLOW);
    ui::print(hx, 19, "C", 0xE0);  ui::print(hx + 2, 19, "You", C_WHITE);
    ui::print(hx + 10, 19, "S", C_LCYAN);    ui::print(hx + 12, 19, "Start", C_WHITE);
    ui::print(hx + 22, 19, "F", C_LMAGENTA); ui::print(hx + 24, 19, "Finish", C_WHITE);
    ui::print(hx, 20, "O", C_LRED);   ui::print(hx + 2, 20, "Obstacle +2 s, -15 HP", C_WHITE);
    ui::print(hx, 21, "P", C_LGREEN); ui::print(hx + 2, 21, "Power-up -2 s, +8 fuel", C_WHITE);
    ui::print(hx, 23, "Arrow keys / WASD: drive      X / Esc: quit", C_GRAY);
    ui::print(hx, 25, "RECENT EVENTS", C_LYELLOW);

    EventTracker events;
    ArrayQueue<string> log(4);
    raceLog(log, "Reach the F before you run dry!");
    drawRaceLog(hx, log);

    int startY = MAZE_Y + g->drawnHeight() + 2;
    ui::center(startY, "Press any key to start the engine...", C_LYELLOW);
    ui::readKey();
    ui::print(0, startY, string(ui::width(), ' '), C_WHITE);

    chrono::high_resolution_clock::time_point t0 = chrono::high_resolution_clock::now();
    bool done = false, quit = false;
    double lastShown = -1;

    while (!done) {
        chrono::duration<double> run = chrono::high_resolution_clock::now() - t0;
        double shown = (run.count() + events.calculateDuration().count()) * mult;
        if (shown < 0) shown = 0;
        if (shown - lastShown >= 0.1 || lastShown < 0) {
            ui::print(hx, 9, ui::pad("Time   : " + fmtSec(shown), HUD_W), C_LYELLOW);
            ui::print(hx, 10, ui::pad("Steps  : " + to_string(res.steps) + "   (shortest: " + to_string(res.optimal) + ")", HUD_W), C_WHITE);
            ui::print(hx, 13, "Fuel   : ", C_WHITE);
            ui::print(hx + 9, 13, gauge(fuel, fuelCap, 16), fuel * 4 < fuelCap ? C_LRED : C_LGREEN);
            ui::print(hx + 26, 13, ui::pad(to_string(fuel) + "/" + to_string(fuelCap), 12), C_WHITE);
            ui::print(hx, 14, "Health : ", C_WHITE);
            ui::print(hx + 9, 14, gauge(hp, hpMax, 16), hp * 4 < hpMax ? C_LRED : C_LGREEN);
            ui::print(hx + 26, 14, ui::pad(to_string(hp) + "/" + to_string(hpMax), 12), C_WHITE);
            ui::print(hx, 15, ui::pad("Hits   : " + to_string(res.obstacles) + " obstacle(s)   Power-ups: " + to_string(res.powerups), HUD_W), C_GRAY);
            lastShown = shown;
        }
        if (!_kbhit()) { Sleep(20); continue; }

        int k = ui::readKey();
        string dir = "";
        if (k == K_UP || k == 'w' || k == 'W')         dir = "up";
        else if (k == K_DOWN || k == 's' || k == 'S')  dir = "down";
        else if (k == K_LEFT || k == 'a' || k == 'A')  dir = "left";
        else if (k == K_RIGHT || k == 'd' || k == 'D') dir = "right";
        else if (k == 'x' || k == 'X' || k == K_ESC)   { quit = true; break; }
        if (dir.empty()) continue;

        if (g->MoveCar(dir)) {
            res.steps++;
            fuel--;
            res.fuelUsed++;
            if (g->isAtFinish()) { res.finished = true; done = true; raceLog(log, "Finish line!"); }
            else if (g->isAtObstacle()) {
                events.addEvent("obstacle");
                res.obstacles++;
                hp -= OBSTACLE_DAMAGE;
                raceLog(log, "Obstacle!  +2 s, -15 HP");
                if (hp <= 0) { hp = 0; res.reason = "Car wrecked"; done = true; }
            }
            else if (g->isAtPowerup()) {
                events.addEvent("powerup");
                g->consumePowerup();
                res.powerups++;
                fuel += 8; if (fuel > fuelCap) fuel = fuelCap;
                raceLog(log, "Power-up!  -2 s, +8 fuel");
            }
            if (!done && fuel <= 0) { res.reason = "Out of fuel"; done = true; }
        }
        else raceLog(log, "Wall - you can't go " + dir);

        g->printGraph(MAZE_X, MAZE_Y);
        drawRaceLog(hx, log);
        lastShown = -1;
    }
    if (quit) res.reason = "Quit";

    chrono::duration<double> run = chrono::high_resolution_clock::now() - t0;
    double total = (run.count() + events.calculateDuration().count()) * mult;
    res.time = total < 0 ? 0 : total;
    res.durabilityLost = hpStart - hp;
    delete g;
    return res;
}

// ---- applying a race to the database -------------------------------------------
struct RaceOutcome {
    bool ok;                // false = the race could not start (see message)
    string message;
    RaceResult r;
    long prize;
    bool record;
    int rank, total;
    string modelName;
    RaceOutcome() : ok(false), message(""), prize(0), record(false), rank(0), total(0), modelName("") {}
};

inline string canRaceReason(Database& db, int playerId) {
    Player* p = db.players.find(playerId);
    if (p == nullptr) return "Player not found";
    if (p->selected < 0 || p->selected >= p->ownedCount) return "Select a car in the Garage first";
    OwnedCar& oc = p->owned[p->selected];
    CarModel* m = db.cars.find(oc.modelId);
    if (m == nullptr) return "Your car model was removed from the catalogue - sell it in the Garage";
    if (oc.durability < OBSTACLE_DAMAGE) return "Your car is too damaged - repair it in the Garage";
    return "";
}

// soloRewards = true: prize money is paid per race (normal race).  false: tournament race.
inline RaceOutcome doRace(Database& db, int playerId, int trackId, bool soloRewards) {
    RaceOutcome out;
    string why = canRaceReason(db, playerId);
    Track* track = db.tracks.find(trackId);
    if (why.empty() && track == nullptr) why = "Track not found";
    if (!why.empty()) { out.message = why; return out; }

    Player* p = db.players.find(playerId);
    OwnedCar car = p->owned[p->selected];
    CarModel model = *db.cars.find(car.modelId);
    Track tr = *track;
    string driverName = p->display;
    Player snapshot = *p;                                   // runRace only reads it

    out.r = runRace(snapshot, car, model, tr);
    out.ok = true;
    out.modelName = model.model;
    if (!out.r.finished && out.r.reason == "Quit") return out;     // abandoned: nothing changes

    p = db.players.find(playerId);                          // re-find (pointers are only short-lived)
    if (p == nullptr) return out;
    p->races++;
    OwnedCar& oc = p->owned[p->selected];
    oc.durability -= out.r.durabilityLost;
    if (oc.durability < 0) oc.durability = 0;

    if (out.r.finished) {
        p->finishes++;
        out.rank = db.rankOnTrack(trackId, out.r.time, out.total, out.record);   // AVL rank
        if (out.record) p->wins++;
        if (soloRewards) {
            out.prize = tr.reward;
            if (out.record) out.prize += tr.reward / 2;                          // record bonus
            p->money += out.prize;
        }
    }
    db.logRace(playerId, model.id, trackId, out.r.time, out.r.steps, out.r.finished);
    db.save();
    return out;
}

inline void showRaceOutcome(const RaceOutcome& o, const string& trackName) {
    ui::clearScreen();
    ui::banner();
    if (!o.ok) { ui::center(10, o.message, C_LRED); ui::waitForKey(); return; }
    if (o.r.finished) ui::center(6, "F I N I S H E D !", C_LGREEN);
    else ui::center(6, o.r.reason == "Quit" ? "RACE ABANDONED" : "D N F  -  " + o.r.reason, C_LRED);

    int w = 56, x = (ui::width() - w) / 2;
    ui::box(x, 8, w, 16, C_GRAY);
    int tx = x + 4, y = 10;
    ui::print(tx, y++, "Track       : " + trackName, C_BWHITE);
    ui::print(tx, y++, "Car         : " + o.modelName, C_BWHITE);
    y++;
    if (o.r.finished) ui::print(tx, y++, "FINAL TIME  : " + fmtSec(o.r.time), C_LYELLOW);
    else ui::print(tx, y++, "Time        : " + fmtSec(o.r.time) + " (no result)", C_GRAY);
    int eff = o.r.steps > 0 ? o.r.optimal * 100 / o.r.steps : 100;
    ui::print(tx, y++, "Steps       : " + to_string(o.r.steps) + " (shortest " + to_string(o.r.optimal) + ", " + to_string(eff) + "% efficient)", C_WHITE);
    ui::print(tx, y++, "Obstacles   : " + to_string(o.r.obstacles) + "   Power-ups: " + to_string(o.r.powerups), C_WHITE);
    ui::print(tx, y++, "Fuel used   : " + to_string(o.r.fuelUsed) + "   Damage taken: " + to_string(o.r.durabilityLost) + " HP", C_WHITE);
    if (o.r.finished) {
        ui::print(tx, y++, "Track rank  : #" + to_string(o.rank) + " of " + to_string(o.total), C_LCYAN);
        if (o.prize > 0) ui::print(tx, y++, "Prize money : " + fmtMoney(o.prize), C_LGREEN);
        if (o.record) ui::print(tx, y++, "*** NEW TRACK RECORD! ***", C_LYELLOW);
    }
    ui::waitForKey();
}
