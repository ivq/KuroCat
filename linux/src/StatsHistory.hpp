#pragma once
#ifndef KUROCAT_STATS_HISTORY_HPP
#define KUROCAT_STATS_HISTORY_HPP

#include <sqlite3.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

struct StatsRow {
    std::string day;
    int keys = 0;
    int pets = 0;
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
        if (ok)
            ok =
                sqlite3_prepare_v2(
                    db,
                    "INSERT OR REPLACE INTO daily_stats(day,keys,pets) VALUES(?,?,?)",
                    -1, &stmt, nullptr) == SQLITE_OK;
        if (ok) {
            sqlite3_bind_text(stmt, 1, row.day.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 2, std::max(0, row.keys));
            sqlite3_bind_int(stmt, 3, std::max(0, row.pets));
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
        if (ok)
            ok =
                sqlite3_prepare_v2(
                    db,
                    "SELECT day,keys,pets FROM daily_stats WHERE day >= ? AND day <= ? ORDER BY day DESC",
                    -1, &stmt, nullptr) == SQLITE_OK;
        if (ok) {
            sqlite3_bind_text(stmt, 1, from.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, to.c_str(), -1, SQLITE_TRANSIENT);
            int rc;
            while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
                const unsigned char *day = sqlite3_column_text(stmt, 0);
                if (day)
                    rows->push_back({ reinterpret_cast<const char *>(day),
                                      sqlite3_column_int(stmt, 1),
                                      sqlite3_column_int(stmt, 2) });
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
};
#endif
