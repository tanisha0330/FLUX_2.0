#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <chrono>
#include <cstdlib>

#include <grpcpp/grpcpp.h>
#include "flux.grpc.pb.h"

using grpc::Channel;
using grpc::ClientContext;
using grpc::Status;
using flux::FluxMaster;
using flux::HeartbeatRequest;
using flux::HeartbeatResponse;

class FluxWorkerClient {
 public:
  FluxWorkerClient(std::shared_ptr<Channel> channel)
      : stub_(FluxMaster::NewStub(channel)) {}

  // Assembles the client's payload, sends it and presents the response back
  bool SendHeartbeat(const std::string& worker_id) {
    // Data we are sending to the server.
    HeartbeatRequest request;
    request.set_worker_id(worker_id);
    request.set_timestamp(std::chrono::duration_cast<std::chrono::seconds>(
                              std::chrono::system_clock::now().time_since_epoch())
                              .count());

    // Container for the data we expect from the server.
    HeartbeatResponse reply;
    
    // Context for the client.
    ClientContext context;

    // The actual synchronous RPC.
    Status status = stub_->SendHeartbeat(&context, request, &reply);

    // Act upon its status.
    if (status.ok()) {
      return reply.acknowledged();
    } else {
      std::cout << "RPC failed: " << status.error_code() << ": " 
                << status.error_message() << std::endl;
      return false;
    }
  }

 private:
  std::unique_ptr<FluxMaster::Stub> stub_;
};

int main(int argc, char** argv) {
  // Grab connection strings from Docker environment variables if they exist
  std::string target_str = "localhost:8081";
  if (const char* env_target = std::getenv("MASTER_HOST")) {
      target_str = env_target;
  }
  
  std::string worker_id = "worker-001";
  if (const char* env_worker_id = std::getenv("WORKER_ID")) {
      worker_id = env_worker_id;
  }
  
  // Creates an insecure connection channel pointing to the Master
  FluxWorkerClient flux_worker(
      grpc::CreateChannel(target_str, grpc::InsecureChannelCredentials()));
      
  std::cout << "Connecting to Master at " << target_str << " as Entity: " << worker_id << std::endl;

  while (true) {
    bool ack = flux_worker.SendHeartbeat(worker_id);
    if (ack) {
      std::cout << "Heartbeat acknowledged by Master." << std::endl;
    } else {
      std::cout << "Master failed to acknowledge heartbeat." << std::endl;
    }
    
    // Sleep for 2 seconds before the next heartbeat
    std::this_thread::sleep_for(std::chrono::seconds(2));
  }

  return 0;
}
