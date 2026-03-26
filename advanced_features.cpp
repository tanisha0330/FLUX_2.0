/*
 * ADVANCED FLUX 2.0 FEATURES
 * 
 * This file contains the foundational logic required to implement
 * Fencing Tokens (Master side) and Log Batching (Worker side).
 *
 * You can graft these snippets directly into master_grpc.cpp,
 * db_manager.cpp, and worker_grpc.cpp!
 */

#include <iostream>
#include <string>
#include <vector>
#include <mutex>
#include <memory>
// (Assume SQLite and gRPC headers are included)

// =========================================================================
// FEATURE 1: FENCING TOKENS (MASTER & DB MANAGER SIDE)
// =========================================================================

/*
 * Goal: Reject ghost writes from 'Dead' workers that woke up with a frozen state.
 * 
 * Required PROTO Modifications:
 * message TaskResultRequest {
 *   string task_id = 1;
 *   string worker_id = 2;
 *   int32 fence_token = 3;  // <--- The assigned version number
 *   string status = 4;
 * }
 */

// Inside DbManager::initialize()
// You should update the Tasks Schema to include a FenceToken!
/*
    std::string sql_tasks = 
        "CREATE TABLE IF NOT EXISTS Tasks ("
        "ID TEXT PRIMARY KEY NOT NULL,"
        "AssignedWorker TEXT,"
        "Status TEXT NOT NULL,"
        "FenceToken INTEGER DEFAULT 0,"
        "FOREIGN KEY(AssignedWorker) REFERENCES Workers(ID)"
        ");";
*/

// Add this function to your DbManager class
/*
bool DbManager::verify_and_complete_task(const std::string& task_id, const std::string& worker_id, int fence_token) {
    std::string sql = "SELECT FenceToken, AssignedWorker FROM Tasks WHERE ID = '" + task_id + "';";
    sqlite3_stmt* stmt;
    bool accepted = false;
    
    // Validate the token against the absolute source of truth in SQLite
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            int db_token = sqlite3_column_int(stmt, 0);
            std::string db_worker = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            
            // FENCING LOGIC: If the database's version of the token exceeds the worker's token,
            // or the worker has been unassigned, we completely reject the state modification!
            if (db_token == fence_token && db_worker == worker_id) {
                accepted = true;
            }
        }
    }
    sqlite3_finalize(stmt);
    
    if (accepted) {
        // Officially mark as done now that we are confident we avoided a split-brain ghost write!
        execute_query("UPDATE Tasks SET Status='COMPLETED' WHERE ID='" + task_id + "';");
    }
    
    return accepted;
}
*/


// =========================================================================
// FEATURE 2: LOG BATCHING (WORKER SIDE)
// =========================================================================

/*
 * Goal: Don't choke the master server by firing a gRPC call for every single 
 * output line. Buffer 10 log lines locally and fire them entirely in one go.
 * 
 * Required PROTO Modifications:
 * message LogBatchRequest {
 *   string worker_id = 1;
 *   repeated string log_lines = 2; // <--- Sending an array instead of a string
 * }
 * rpc StreamLogs (LogBatchRequest) returns (LogBatchResponse);
 */

// A thread-safe class you can add to worker_grpc.cpp!
class LogBatcher {
public:
    LogBatcher(/* std::shared_ptr<Channel> channel, */ const std::string& worker_id)
        : /* stub_(FluxMaster::NewStub(channel)), */ worker_id_(worker_id) {}

    // Any function throwing stdout or stderr will call this method
    void queue_log(const std::string& log_line) {
        std::lock_guard<std::mutex> lock(mtx_);
        buffer_.push_back(log_line);
        
        // Once our local buffer hits 10 lines, dump it to gRPC!
        if (buffer_.size() >= 10) {
            flush_logs_internal();
        }
    }

    // Call this if a task finishes early but still has 3 lines left in the buffer.
    void manual_flush() {
        std::lock_guard<std::mutex> lock(mtx_);
        flush_logs_internal();
    }

private:
    void flush_logs_internal() {
        if (buffer_.empty()) return;

        /*
        // Build the precise gRPC Request
        LogBatchRequest request;
        request.set_worker_id(worker_id_);
        
        for (const auto& line : buffer_) {
            request.add_log_lines(line); // Append payload seamlessly!
        }
        
        // Perform the gRPC call
        LogBatchResponse reply;
        ClientContext context;
        Status status = stub_->StreamLogs(&context, request, &reply);
        
        if (!status.ok()) {
            std::cerr << "Log flush dropped due to network issues!" << std::endl;
        }
        */

        std::cout << "[WORKER] Simulated gRPC flush of " << buffer_.size() << " grouped logs to Master!" << std::endl;
        
        // Empties the queue for the next batch
        buffer_.clear(); 
    }

    // std::unique_ptr<FluxMaster::Stub> stub_;
    std::string worker_id_;
    std::vector<std::string> buffer_;
    std::mutex mtx_;
};
