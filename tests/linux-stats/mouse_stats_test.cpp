#include "../../linux/src/CatPhysics.hpp"
#include "../../linux/src/StatsHistory.hpp"

#include <cassert>
#include <cstdlib>
#include <string>
#include <vector>

int main() {
    char root[] = "/tmp/kurocat-stats-XXXXXX";
    assert(mkdtemp(root));
    assert(setenv("XDG_DATA_HOME", root, 1) == 0);
    assert(setenv("XDG_CONFIG_HOME", root, 1) == 0);
    const std::string dir = std::string(root) + "/kurocat";
    assert(g_mkdir_with_parents(dir.c_str(), 0700) == 0);

    sqlite3* db = nullptr;
    assert(sqlite3_open(StatsHistory::path().c_str(), &db) == SQLITE_OK);
    assert(sqlite3_exec(db, "CREATE TABLE daily_stats(day TEXT PRIMARY KEY, keys INTEGER NOT NULL, pets INTEGER NOT NULL); INSERT INTO daily_stats VALUES('2020-01-01', 42, 2);", nullptr, nullptr, nullptr) == SQLITE_OK);
    sqlite3_close(db);

    std::vector<StatsRow> rows;
    assert(StatsHistory::read("2020-01-01", "2020-01-01", &rows));
    assert(rows.size() == 1 && rows[0].keys == 42 && rows[0].clicks[0] == -1 && rows[0].clicks[1] == -1 && rows[0].clicks[2] == -1);
    assert(sqlite3_open(StatsHistory::path().c_str(), &db) == SQLITE_OK);
    assert(sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr) == SQLITE_OK);
    assert(!StatsHistory::archive({"2020-01-02", 100, 4, {11, 22, 33}}));
    assert(sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr) == SQLITE_OK);
    sqlite3_close(db);
    assert(StatsHistory::read("2020-01-01", "2020-01-02", &rows));
    assert(rows.size() == 1 && rows[0].clicks[0] == -1);
    assert(StatsHistory::archive({"2020-01-02", 100, 4, {11, 22, 33}}));
    assert(StatsHistory::read("2020-01-01", "2020-01-02", &rows));
    assert(rows.size() == 2 && rows[0].day == "2020-01-02");
    assert(rows[0].clicks[0] == 11 && rows[0].clicks[1] == 22 && rows[0].clicks[2] == 33);
    assert(rows[1].clicks[0] == -1 && rows[1].keys == 42);
    assert(StatsHistory::archive({"2020-01-02", 101, 5, {12, 23, 34}}));
    assert(StatsHistory::read("2020-01-02", "2020-01-02", &rows));
    assert(rows.size() == 1 && rows[0].keys == 101 && rows[0].clicks[0] == 12 && rows[0].clicks[1] == 23 && rows[0].clicks[2] == 34);

    const std::string today = CatSettings::todayDateString();
    CatSettings::saveStats(today, 123, 4, 8, {5, 6, 7});
    std::string day; int keys, pets, total; std::array<int, 3> clicks{};
    CatSettings::loadStats(day, keys, pets, total, clicks);
    assert(day == today && keys == 123 && pets == 4 && total == 8);
    assert(clicks[0] == 5 && clicks[1] == 6 && clicks[2] == 7);
    {
        std::ofstream legacy(dir + "/stats.ini");
        legacy << "statsDay=" << today << "\ntodayKeys=9\ntodayPets=2\npetCount=8\n";
    }
    CatSettings::loadStats(day, keys, pets, total, clicks);
    assert(keys == 9 && pets == 2 && total == 8 && clicks[0] == 0 && clicks[1] == 0 && clicks[2] == 0);
    CatSettings::saveStats("2020-01-01", 123, 4, 8, {5, 6, 7});
    CatSettings::loadStats(day, keys, pets, total, clicks);
    assert(day == today && keys == 0 && pets == 0 && total == 8);
    assert(clicks[0] == 0 && clicks[1] == 0 && clicks[2] == 0);
    assert(std::remove(StatsHistory::path().c_str()) == 0);
    assert(StatsHistory::archive({"2020-02-01", 7, 8, {1, 2, 3}}));
    assert(StatsHistory::read("2020-02-01", "2020-02-01", &rows));
    assert(rows.size() == 1 && rows[0].clicks[0] == 1 && rows[0].clicks[1] == 2 && rows[0].clicks[2] == 3);
    assert(std::remove(StatsHistory::path().c_str()) == 0);
    assert(std::remove((dir + "/stats.ini").c_str()) == 0);
    assert(rmdir(dir.c_str()) == 0);
    assert(rmdir(root) == 0);
}
