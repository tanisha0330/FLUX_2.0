#include "db_manager.h"
#include <iostream>
#include <string>
#include <nlohmann/json.hpp>

DbManager::DbManager(const std::string& db_path) : db_(nullptr) {
    if (sqlite3_open(db_path.c_str(), &db_) != SQLITE_OK) {
        std::cerr << "Can't open database: " << sqlite3_errmsg(db_) << std::endl;
    }
}

DbManager::~DbManager() {
    if (db_) {
        sqlite3_close(db_);
    }
}

bool DbManager::execute_query(const std::string& query) {
    char* err_msg = nullptr;
    if (sqlite3_exec(db_, query.c_str(), nullptr, 0, &err_msg) != SQLITE_OK) {
        std::cerr << "SQL error: " << err_msg << std::endl;
        sqlite3_free(err_msg);
        return false;
    }
    return true;
}

bool DbManager::initialize() {
    // 1. Create Workers Table
    std::string sql_workers = 
        "CREATE TABLE IF NOT EXISTS Workers ("
        "ID TEXT PRIMARY KEY NOT NULL,"
        "Status TEXT NOT NULL,"
        "LastSeen INTEGER NOT NULL"
        ");";

    // 2. Create Tasks Table
    std::string sql_tasks = 
        "CREATE TABLE IF NOT EXISTS Tasks ("
        "ID TEXT PRIMARY KEY NOT NULL,"
        "AssignedWorker TEXT,"
        "Status TEXT NOT NULL,"
        "FOREIGN KEY(AssignedWorker) REFERENCES Workers(ID)"
        ");";

    return execute_query(sql_workers) && execute_query(sql_tasks);
}

bool DbManager::update_worker_heartbeat(const std::string& worker_id, int64_t timestamp) {
    // UPSERT (Insert or Update if ID already exists). Requires SQLite 3.24.0+
    std::string sql = "INSERT INTO Workers (ID, Status, LastSeen) "
                      "VALUES ('" + worker_id + "', 'ALIVE', " + std::to_string(timestamp) + ") "
                      "ON CONFLICT(ID) DO UPDATE SET Status='ALIVE', LastSeen=" + std::to_string(timestamp) + ";";
    return execute_query(sql);
}

int DbManager::mark_dead_workers(int64_t current_time_seconds) {
    // Calculate the threshold for what constitutes a "DEAD" instance (10 seconds ago)
    int64_t cutoff_time = current_time_seconds - 10;
    
    // Only target workers currently marked as ALIVE to avoid redundant updates
    std::string sql = "UPDATE Workers SET Status='DEAD' WHERE Status='ALIVE' AND LastSeen < " + std::to_string(cutoff_time) + ";";
    
    if (execute_query(sql)) {
        // Return the number of rows modified by our UPDATE query
        return sqlite3_changes(db_); 
    }
    return 0;
}

std::string DbManager::get_all_workers_json() {
    std::string sql = "SELECT ID, Status, LastSeen FROM Workers;";
    nlohmann::json workers_arr = nlohmann::json::array();
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            nlohmann::json w;
            w["id"] = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            w["status"] = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            w["last_seen"] = sqlite3_column_int64(stmt, 2);
            workers_arr.push_back(w);
        }
    }
    sqlite3_finalize(stmt);
    
    return workers_arr.dump();
}
