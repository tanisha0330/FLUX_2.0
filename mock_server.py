import asyncio
import websockets
import json
import time

workers = [
    {"id": "worker-alpha-x1", "status": "ALIVE", "last_seen": int(time.time())},
    {"id": "worker-beta-c4", "status": "ALIVE", "last_seen": int(time.time()) - 2},
    {"id": "ghost-v9-z1", "status": "DEAD", "last_seen": int(time.time()) - 15},
]

async def handler(websocket):
    print("Dashboard React Frontend connected via WebSocket!")
    try:
        while True:
            # Continually refresh alive timestamps simulating gRPC heartbeats
            for w in workers:
                if w["status"] == "ALIVE":
                    w["last_seen"] = int(time.time())
            
            # Broadcast the simulated SQLite Dump to React!
            await websocket.send(json.dumps(workers))
            
            # Check if the React Send Button was clicked
            try:
                # Wait for max 1 second for inbound messages
                msg = await asyncio.wait_for(websocket.recv(), timeout=1.0)
                print(f"\n[INBOUND] Master received new task assignment from Dashboard: \n{msg}\n")
            except asyncio.TimeoutError:
                pass
    except Exception as e:
         print("Dashboard React Frontend disconnected.")

async def main():
    # Listen purely on localhost:3000 mapping exactly to the React fetch route!
    async with websockets.serve(handler, "localhost", 3000):
        print("Mock C++ (Crow) WebSocket Server running on ws://localhost:3000")
        await asyncio.Future()

if __name__ == "__main__":
    asyncio.run(main())
