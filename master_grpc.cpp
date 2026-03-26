#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <chrono>
#include <atomic>
#include <mutex>
#include <unordered_set>

#include <grpcpp/grpcpp.h>
#include <crow.h>

#include "flux.grpc.pb.h"
#include "db_manager.h"

using grpc::Server;
using grpc::ServerAsyncResponseWriter;
using grpc::ServerBuilder;
using grpc::ServerCompletionQueue;
using grpc::ServerContext;
using grpc::Status;
using flux::FluxMaster;
using flux::HeartbeatRequest;
using flux::HeartbeatResponse;

class FluxMasterImpl final {
 public:
  FluxMasterImpl() : db_("flux_state.db"), is_running_(false) {
    db_.initialize();
  }

  ~FluxMasterImpl() {
    is_running_ = false;
    app_.stop();
    if (ws_thread_ && ws_thread_->joinable()) {
      ws_thread_->join();
    }
    if (reaper_thread_ && reaper_thread_->joinable()) {
      reaper_thread_->join();
    }
    server_->Shutdown();
    cq_->Shutdown();
  }

  void Run() {
    // 1. Setup gRPC
    std::string server_address("0.0.0.0:8081");
    ServerBuilder builder;
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service_);
    cq_ = builder.AddCompletionQueue();
    server_ = builder.BuildAndStart();
    std::cout << "Async gRPC Server listening on " << server_address << std::endl;

    // 2. Setup Crow WebSocket Server in background
    is_running_ = true;
    ws_thread_ = std::make_unique<std::thread>(&FluxMasterImpl::RunWebSocketServer, this);

    // 3. Start background reaper/broadcaster thread
    reaper_thread_ = std::make_unique<std::thread>(&FluxMasterImpl::ReaperAndBroadcastLoop, this);

    // 4. Block Main Thread on gRPC Completion Queue Loop
    HandleRpcs();
  }

 private:
  class CallData {
   public:
    CallData(FluxMaster::AsyncService* service, ServerCompletionQueue* cq, DbManager* db)
        : service_(service), cq_(cq), db_(db), responder_(&ctx_), status_(CREATE) {
      Proceed();
    }

    void Proceed() {
      if (status_ == CREATE) {
        status_ = PROCESS;
        service_->RequestSendHeartbeat(&ctx_, &request_, &responder_, cq_, cq_, this);
        
      } else if (status_ == PROCESS) {
        new CallData(service_, cq_, db_);
        std::cout << "Received heartbeat from worker: " << request_.worker_id() 
                  << " [Timestamp: " << request_.timestamp() << "]" << std::endl;

        db_->update_worker_heartbeat(request_.worker_id(), request_.timestamp());

        reply_.set_acknowledged(true);
        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
        
      } else {
        GPR_ASSERT(status_ == FINISH);
        delete this;
      }
    }

   private:
    FluxMaster::AsyncService* service_;
    ServerCompletionQueue* cq_;
    DbManager* db_;
    ServerContext ctx_;

    HeartbeatRequest request_;
    HeartbeatResponse reply_;
    ServerAsyncResponseWriter<HeartbeatResponse> responder_;

    enum CallStatus { CREATE, PROCESS, FINISH };
    CallStatus status_;
  };

  void HandleRpcs() {
    new CallData(&service_, cq_.get(), &db_);
    
    void* tag;
    bool ok;
    while (true) {
      GPR_ASSERT(cq_->Next(&tag, &ok));
      GPR_ASSERT(ok);
      static_cast<CallData*>(tag)->Proceed();
    }
  }

  void RunWebSocketServer() {
    // Defines a WebSocket endpoint pushing React updates at ws://localhost:3000/ws
    CROW_WEBSOCKET_ROUTE(app_, "/ws")
      .onopen([&](crow::websocket::connection& conn) {
          std::lock_guard<std::mutex> _(mtx_);
          clients_.insert(&conn);
          std::cout << "WebSocket Client Connected!" << std::endl;
      })
      .onclose([&](crow::websocket::connection& conn, const std::string& reason) {
          std::lock_guard<std::mutex> _(mtx_);
          clients_.erase(&conn);
          std::cout << "WebSocket Client Disconnected!" << std::endl;
      })
      .onmessage([&](crow::websocket::connection&, const std::string&, bool) {
          // This server purely pushes data, so we ignore inbound JSON
      });
      
    // Start Crow asynchronously on port 3000
    app_.port(3000).multithreaded().run();
  }

  void ReaperAndBroadcastLoop() {
    while (is_running_) {
      int64_t now = std::chrono::duration_cast<std::chrono::seconds>(
                        std::chrono::system_clock::now().time_since_epoch()).count();
      
      // Sweep dead workers
      int dead_count = db_.mark_dead_workers(now);
      if (dead_count > 0) {
        std::cout << "[Reaper] Marked " << dead_count << " worker(s) as DEAD." << std::endl;
      }

      // Format state buffer and broadcast
      std::string json_payload = db_.get_all_workers_json();
      {
        std::lock_guard<std::mutex> _(mtx_);
        for (auto* conn : clients_) {
          conn->send_text(json_payload);
        }
      }
      
      // Execute this snapshot sweep / push every 1 second
      std::this_thread::sleep_for(std::chrono::seconds(1));
    }
  }

  // gRPC State
  std::unique_ptr<ServerCompletionQueue> cq_;
  FluxMaster::AsyncService service_;
  std::unique_ptr<Server> server_;

  // Database State
  DbManager db_;
  std::atomic<bool> is_running_;

  // WebSocket Server State
  crow::SimpleApp app_;
  std::mutex mtx_;
  std::unordered_set<crow::websocket::connection*> clients_;
  std::unique_ptr<std::thread> ws_thread_;
  std::unique_ptr<std::thread> reaper_thread_;
};

int main(int argc, char** argv) {
  FluxMasterImpl server;
  server.Run();
  return 0;
}
