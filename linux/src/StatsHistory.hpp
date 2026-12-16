#pragma once
#ifndef KUROCAT_STATS_HISTORY_HPP
#define KUROCAT_STATS_HISTORY_HPP

#include <sqlite3.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <string>
#include <vector>

struct StatsRow {
    std::string day;
    int keys = 0;
    int pets = 0;
    std::array<int, 3> clicks = { -1, -1, -1 };
};

class StatsHistory {
public:
    static std::string path()
    {
        return std::string(g_get_user_data_dir()) + "/kurocat/stats.sqlite3";
    }

    static bool archive(const StatsRow &row)
    {
        std::string dir = std::string(g_get_user_data_dir()) + "/kurocat";
        if (g_mkdir_with_parents(dir.c_str(), 0700) != 0)
            return false;
        sqlite3 *db = nullptr;
        sqlite3_stmt *stmt = nullptr;
        bool ok = sqlite3_open_v2(path().c_str(), &db,
                                  SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
                                  nullptr) == SQLITE_OK;
        if (ok && g_chmod(path().c_str(), 0600) != 0)
            ok = false;
        if (ok)
            sqlite3_busy_timeout(db, 1000);
        if (ok)
            ok =
                sqlite3_exec(
                    db,
                    "BEGIN IMMEDIATE; CREATE TABLE IF NOT EXISTS daily_stats (day TEXT PRIMARY KEY, keys INTEGER NOT NULL CHECK(keys >= 0), pets INTEGER NOT NULL CHECK(pets >= 0));",
                    nullptr, nullptr, nullptr) == SQLITE_OK;
        std::array<bool, 3> columns{};
        if (ok)
            ok = clickColumns(db, &columns);
        const char *names[] = { "left_clicks", "right_clicks", "middle_clicks" };
        for (size_t i = 0; ok && i < columns.size(); ++i) {
            if (!columns[i]) {
                const std::string sql = std::string("ALTER TABLE daily_stats ADD COLUMN ") + names[i] + " INTEGER CHECK(" + names[i] + " >= 0)";
                ok = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr) == SQLITE_OK;
            }
        }
        if (ok)
            ok =
                sqlite3_prepare_v2(
                    db,
                    "INSERT OR REPLACE INTO daily_stats(day,keys,pets,left_clicks,right_clicks,middle_clicks) VALUES(?,?,?,?,?,?)",
                    -1, &stmt, nullptr) == SQLITE_OK;
        if (ok) {
            sqlite3_bind_text(stmt, 1, row.day.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 2, std::max(0, row.keys));
            sqlite3_bind_int(stmt, 3, std::max(0, row.pets));
            for (size_t i = 0; i < row.clicks.size(); ++i) {
                if (row.clicks[i] < 0) sqlite3_bind_null(stmt, 4 + i);
                else sqlite3_bind_int(stmt, 4 + i, row.clicks[i]);
            }
            ok = sqlite3_step(stmt) == SQLITE_DONE;
        }
        if (stmt)
            sqlite3_finalize(stmt);
        if (ok)
            ok = sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr) ==
                 SQLITE_OK;
        if (!ok && db) {
            std::fprintf(stderr, "kurocat: statistics archive failed: %s\n",
                         sqlite3_errmsg(db));
            sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
        }
        if (db)
            sqlite3_close(db);
        return ok;
    }

    static bool read(const std::string &from, const std::string &to,
                     std::vector<StatsRow> *rows)
    {
        rows->clear();
        if (!g_file_test(path().c_str(), G_FILE_TEST_EXISTS))
            return true;
        sqlite3 *db = nullptr;
        sqlite3_stmt *stmt = nullptr;
        bool ok = sqlite3_open_v2(path().c_str(), &db, SQLITE_OPEN_READONLY,
                                  nullptr) == SQLITE_OK;
        if (ok)
            sqlite3_busy_timeout(db, 1000);
        std::array<bool, 3> columns{};
        if (ok)
            ok = clickColumns(db, &columns);
        std::string sql = "SELECT day,keys,pets";
        const char *names[] = { "left_clicks", "right_clicks", "middle_clicks" };
        for (size_t i = 0; i < columns.size(); ++i)
            sql += columns[i] ? std::string(",") + names[i] : ",NULL";
        sql += " FROM daily_stats WHERE day >= ? AND day <= ? ORDER BY day DESC";
        if (ok)
            ok =
                sqlite3_prepare_v2(
                    db,
                    sql.c_str(),
                    -1, &stmt, nullptr) == SQLITE_OK;
        if (ok) {
            sqlite3_bind_text(stmt, 1, from.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, to.c_str(), -1, SQLITE_TRANSIENT);
            int rc;
            while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
                const unsigned char *day = sqlite3_column_text(stmt, 0);
                if (day) {
                    StatsRow row{ reinterpret_cast<const char *>(day),
                                  sqlite3_column_int(stmt, 1), sqlite3_column_int(stmt, 2) };
                    for (size_t i = 0; i < row.clicks.size(); ++i)
                        if (sqlite3_column_type(stmt, 3 + i) != SQLITE_NULL)
                            row.clicks[i] = sqlite3_column_int(stmt, 3 + i);
                    rows->push_back(row);
                }
            }
            ok = rc == SQLITE_DONE;
        }
        if (!ok && db)
            std::fprintf(stderr, "kurocat: statistics query failed: %s\n",
                         sqlite3_errmsg(db));
        if (stmt)
            sqlite3_finalize(stmt);
        if (db)
            sqlite3_close(db);
        return ok;
    }

private:
    static bool clickColumns(sqlite3 *db, std::array<bool, 3> *columns)
    {
        sqlite3_stmt *stmt = nullptr;
        if (sqlite3_prepare_v2(db, "PRAGMA table_info(daily_stats)", -1, &stmt, nullptr) != SQLITE_OK)
            return false;
        const char *names[] = { "left_clicks", "right_clicks", "middle_clicks" };
        int rc;
        bool foundTable = false;
        while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
            foundTable = true;
            const char *name = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
            if (!name) continue;
            for (size_t i = 0; i < columns->size(); ++i)
                if (std::string(name) == names[i]) (*columns)[i] = true;
        }
        sqlite3_finalize(stmt);
        return rc == SQLITE_DONE && foundTable;
    }
};
#endif
