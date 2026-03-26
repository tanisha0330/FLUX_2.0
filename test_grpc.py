import grpc
import flux_pb2
import flux_pb2_grpc
from concurrent import futures
import time

class FluxMasterServicer(flux_pb2_grpc.FluxMasterServicer):
    def SendHeartbeat(self, request, context):
        print(f"[Python Test Master] Received Heartbeat from worker: {request.worker_id} (Time: {request.timestamp})")
        return flux_pb2.HeartbeatResponse(acknowledged=True)

if __name__ == '__main__':
    # Start the test master server
    server = grpc.server(futures.ThreadPoolExecutor(max_workers=2))
    flux_pb2_grpc.add_FluxMasterServicer_to_server(FluxMasterServicer(), server)
    server.add_insecure_port('[::]:8081')
    server.start()
    print("[Python] Test Master Server started on port 8081...")

    # Start a test worker client to test it!
    print("[Python] Worker Client attempting to send heartbeat...")
    with grpc.insecure_channel('localhost:8081') as channel:
        stub = flux_pb2_grpc.FluxMasterStub(channel)
        
        request = flux_pb2.HeartbeatRequest(worker_id="python-worker-test", timestamp=int(time.time()))
        reply = stub.SendHeartbeat(request)
        
        print(f"[Python] Client received acknowledge: {reply.acknowledged}")

    server.stop(None)
    print("Test finished successfully!")
