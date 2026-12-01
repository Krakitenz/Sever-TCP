#include "database.h"
#include "password.h"
#include "common.h"

#include <sqlite3.h>

#include <fmt/format.h>

#include <mutex>
#include <string>

namespace {

    std::mutex  g_db_mutex; 
    sqlite3* g_db = nullptr;

    void fail(const std::string& what) {
        fmt::print(stderr, "SQLite {}: {}\n", what, sqlite3_errmsg(g_db));
    }

}

namespace db {

    bool init(const std::string& filename) {
        if (sqlite3_open(filename.c_str(), &g_db) != SQLITE_OK) {
            fail("open");
            return false;
        }
        const char* sql =
            "CREATE TABLE IF NOT EXISTS users ("
            "  username TEXT PRIMARY KEY,"
            "  password TEXT NOT NULL);"; 
        char* err = nullptr;
        if (sqlite3_exec(g_db, sql, nullptr, nullptr, &err) != SQLITE_OK) {
            fmt::print(stderr, "SQLite create: {}\n", err);
            sqlite3_free(err);
            return false;
        }
        return true;
    }

    bool user_exists(const std::string& login) {
        std::lock_guard<std::mutex> lk(g_db_mutex);
        sqlite3_stmt* st = nullptr;
        if (sqlite3_prepare_v2(g_db, "SELECT 1 FROM users WHERE username = ?;",
            -1, &st, nullptr) != SQLITE_OK) {
            fail("prepare");
            return false;
        }
        sqlite3_bind_text(st, 1, login.c_str(), -1, SQLITE_TRANSIENT);
        bool exists = (sqlite3_step(st) == SQLITE_ROW);
        sqlite3_finalize(st);
        return exists;
    }

    bool register_user(const std::string& login, const std::string& pass) {
        if (login.empty() || pass.empty() ||
            login.size() > MAX_LOGIN || pass.size() > MAX_LOGIN) return false;

        std::lock_guard<std::mutex> lk(g_db_mutex);
        sqlite3_stmt* st = nullptr;
        if (sqlite3_prepare_v2(g_db, "INSERT INTO users(username, password) VALUES(?, ?);",
            -1, &st, nullptr) != SQLITE_OK) {
            fail("prepare");
            return false;
        }
        sqlite3_bind_text(st, 1, login.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st, 2, password::hash(pass).c_str(), -1, SQLITE_TRANSIENT);
        bool ok = (sqlite3_step(st) == SQLITE_DONE);
        sqlite3_finalize(st);
        return ok;
    }

    LoginResult login(const std::string& login, const std::string& pass) {
        std::lock_guard<std::mutex> lk(g_db_mutex);
        sqlite3_stmt* st = nullptr;
        if (sqlite3_prepare_v2(g_db, "SELECT password FROM users WHERE username = ?;",
            -1, &st, nullptr) != SQLITE_OK) {
            fail("prepare");
            return LoginResult::WrongPassword;
        }
        sqlite3_bind_text(st, 1, login.c_str(), -1, SQLITE_TRANSIENT);

        LoginResult result = LoginResult::NoSuchUser;  
        if (sqlite3_step(st) == SQLITE_ROW) {
            const unsigned char* stored = sqlite3_column_text(st, 0);
            result = (stored && password::verify(pass, reinterpret_cast<const char*>(stored)))
                ? LoginResult::Ok
                : LoginResult::WrongPassword; 
        }
        sqlite3_finalize(st);
        return result;
    }

}
