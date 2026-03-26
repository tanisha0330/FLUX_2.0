#pragma once

#include <string>
#include <sqlite3.h>

class DbManager {
public:
    DbManager(const std::string& db_path);
    ~DbManager();

    // Creates the initial schemas and tables
    bool initialize();

    // Inserts or updates the worker's heartbeat in the database
    bool update_worker_heartbeat(const std::string& worker_id, int64_t timestamp);

    // Queries the database to mark any ALIVE worker as DEAD 
    // if their LastSeen was more than 10 seconds ago compared to current_time_seconds.
    // Returns the number of workers marked as dead.
    int mark_dead_workers(int64_t current_time_seconds);

    // Fetches the ID, Status, and LastSeen for all workers formatted as a JSON string
    std::string get_all_workers_json();

private:
    sqlite3* db_;
    bool execute_query(const std::string& query);
};
