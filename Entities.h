#pragma once
// ============================================================================
//  Entities.h  -  the records the management system stores
//    CarModel   : a car in the catalogue (managed by the admin)
//    Track      : a race track = a maze with a fixed seed (managed by the admin)
//    Player     : a user account, wallet, garage (OwnedCar[]) and statistics
//    RaceRecord : one line of race history
// ============================================================================
#include <string>
#include <ctime>
#include "Sorting.h"
using namespace std;

const int MAX_OWNED = 8;      // cars one player can keep in the garage
const int MAX_LEVEL = 3;      // upgrade levels per car
const int OBSTACLE_DAMAGE = 15;

struct CarModel {
    int id;
    string model;
    int speed;          // 1..10   (higher = faster race time)
    int fuel;           // tank size = number of moves
    int durability;     // hit points
    int price;
    CarModel() : id(0), model(""), speed(5), fuel(100), durability(100), price(500) {}
};

struct Track {
    int id;
    string name;
    int size;           // maze is size x size  (5..15)
    int seed;           // same seed = same maze every time, so times are comparable
    int reward;         // prize money for finishing
    Track() : id(0), name(""), size(5), seed(1), reward(100) {}
};

struct OwnedCar {
    int modelId;
    int level;          // 0..MAX_LEVEL
    int durability;     // current hit points
    OwnedCar() : modelId(0), level(0), durability(0) {}
};

struct Player {
    int id;
    string username;
    unsigned long passHash;
    string display;
    long money;
    int races, finishes, wins;       // wins = tournaments won + track records set
    int selected;                    // index into owned[], -1 = none
    OwnedCar owned[MAX_OWNED];
    int ownedCount;

    Player() : id(0), username(""), passHash(0), display(""), money(1000),
        races(0), finishes(0), wins(0), selected(-1), ownedCount(0) {}

    int rating() const { return wins * 25 + finishes * 10; }      // used for tournament seeding
    int indexOfModel(int modelId) const {
        for (int i = 0; i < ownedCount; ++i) if (owned[i].modelId == modelId) return i;
        return -1;
    }
};

struct RaceRecord {
    int id;
    int playerId;
    int modelId;
    int trackId;
    double time;
    int steps;
    bool finished;
    long long ts;       // when it happened (seconds since 1970)
    RaceRecord() : id(0), playerId(0), modelId(0), trackId(0), time(0), steps(0), finished(false), ts(0) {}
};

// ---- game rules derived from the stats ---------------------------------------
inline int effSpeed(const CarModel& m, const OwnedCar& c) { return m.speed + c.level; }
inline int effFuel(const CarModel& m, const OwnedCar& c) { return m.fuel + c.level * 10; }
inline double timeMultiplier(const CarModel& m, const OwnedCar& c) { return 12.0 / (6.0 + effSpeed(m, c)); }
inline int upgradeCost(const CarModel& m, const OwnedCar& c) { return m.price / 4 * (c.level + 1); }
inline int repairCost(const CarModel& m, const OwnedCar& c) {
    int missing = m.durability - c.durability;
    return missing > 0 ? missing * 3 : 0;
}
inline int sellValue(const CarModel& m, const OwnedCar& c) {
    int spent = 0;
    for (int l = 0; l < c.level; ++l) spent += m.price / 4 * (l + 1);
    int base = (m.price + spent) / 2;
    int dur = c.durability < 0 ? 0 : c.durability;
    return base * (50 + 50 * dur / (m.durability > 0 ? m.durability : 1)) / 100;
}

// ---- small helpers ------------------------------------------------------------
inline unsigned long hashPassword(const string& s) {          // djb2 (course project - not real security)
    unsigned long h = 5381;
    string salted = "cg$" + s;
    for (size_t i = 0; i < salted.size(); ++i) h = ((h << 5) + h) + (unsigned char)salted[i];
    return h & 0xFFFFFFFFUL;
}

inline string cleanText(const string& s) {                    // '|' is our file separator
    string out;
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] != '|' && (unsigned char)s[i] >= 32) out += s[i];
    return out;
}

inline bool validUsername(const string& u) {
    if (u.size() < 3 || u.size() > 15) return false;
    for (size_t i = 0; i < u.size(); ++i) {
        char c = u[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok) return false;
    }
    return true;
}

inline string fmtMoney(long m) {
    string digits = to_string(m < 0 ? -m : m), out;
    int cnt = 0;
    for (int i = (int)digits.size() - 1; i >= 0; --i) {
        out = digits[i] + out;
        if (++cnt % 3 == 0 && i > 0) out = "," + out;
    }
    return (m < 0 ? "-$" : "$") + out;
}

inline string fmtSec(double t) {
    long long hundredths = (long long)(t * 100 + 0.5);
    string frac = to_string(hundredths % 100);
    if (frac.size() < 2) frac = "0" + frac;
    return to_string(hundredths / 100) + "." + frac + " s";
}

inline string fmtDate(long long ts) {
    time_t t = (time_t)ts;
    struct tm tmv;
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tmv);
    return buf;
}

// "[#######-----]"  (CP437 block characters)
inline string gauge(int cur, int mx, int width) {
    if (mx < 1) mx = 1;
    if (cur < 0) cur = 0;
    if (cur > mx) cur = mx;
    int filled = cur * width / mx;
    return string(filled, (char)219) + string(width - filled, (char)176);
}

inline int splitFields(const string& line, char sep, string* out, int maxFields) {
    int n = 0;
    size_t start = 0;
    while (n < maxFields) {
        size_t p = line.find(sep, start);
        if (p == string::npos) { out[n++] = line.substr(start); break; }
        out[n++] = line.substr(start, p - start);
        start = p + 1;
    }
    return n;
}
