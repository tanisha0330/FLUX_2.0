import React, { useState, useEffect, useRef } from 'react';

const WorkerDashboard = () => {
  const [workers, setWorkers] = useState([]);
  const [isConnected, setIsConnected] = useState(false);
  const wsRef = useRef(null);

  useEffect(() => {
    // Connect mapping perfectly to the Crow WebSocket on port 3000!
    const ws = new WebSocket('ws://localhost:3000/ws');
    wsRef.current = ws;

    ws.onopen = () => {
      setIsConnected(true);
      console.log('Connected to Flux 2.0 Master');
    };

    ws.onmessage = (event) => {
      try {
        const data = JSON.parse(event.data);
        // data expects the JSON array from DbManager::get_all_workers_json()
        setWorkers(data);
      } catch (err) {
        console.error('Failed to parse WebSocket message', err);
      }
    };

    ws.onclose = () => {
      setIsConnected(false);
      console.log('Disconnected from Flux 2.0 Master');
    };

    // Cleanup on unmount
    return () => {
      ws.close();
    };
  }, []);

  const handleSendTask = (workerId) => {
    if (wsRef.current && wsRef.current.readyState === WebSocket.OPEN) {
      // Craft the task payload. (We will need to update master_grpc.cpp 
      // later to actually process this inbound message!)
      const payload = {
        action: 'NEW_TASK',
        worker_id: workerId,
        command_string: 'EXECUTE_JOB',
        priority: 1
      };
      wsRef.current.send(JSON.stringify(payload));
      console.log(`Sent task to ${workerId}`);
    }
  };

  return (
    <div className="min-h-screen bg-slate-950 text-slate-100 p-8 font-sans transition-colors duration-500">
      <div className="max-w-7xl mx-auto">
        {/* Header section with pulsating Master connection status */}
        <header className="flex justify-between items-center mb-12 border-b border-slate-800 pb-6">
          <div>
            <h1 className="text-4xl font-extrabold tracking-tight bg-clip-text text-transparent bg-gradient-to-r from-blue-400 to-emerald-400">
              Flux 2.0 Engine
            </h1>
            <p className="text-slate-400 mt-2 text-sm uppercase tracking-widest font-semibold">
              Worker Fleet Dashboard
            </p>
          </div>
          <div className="flex items-center gap-3 bg-slate-900/50 p-3 px-5 rounded-full border border-slate-800 backdrop-blur-md shadow-xl">
            <span className="relative flex h-3 w-3">
              {isConnected && (
                <span className="animate-ping absolute inline-flex h-full w-full rounded-full bg-emerald-400 opacity-75"></span>
              )}
              <span className={`relative inline-flex rounded-full h-3 w-3 ${isConnected ? 'bg-emerald-500' : 'bg-red-500'}`}></span>
            </span>
            <span className="text-sm font-medium pr-1 text-slate-300">
              {isConnected ? 'Master Connected' : 'Master Offline'}
            </span>
          </div>
        </header>

        {/* Dynamic Worker Grid */}
        <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 xl:grid-cols-4 gap-6">
          {workers.map((worker) => {
            const isAlive = worker.status === 'ALIVE';
            return (
              <div 
                key={worker.id}
                className={`relative group overflow-hidden rounded-2xl p-[1px] transition-all duration-500 hover:scale-[1.02] ${
                  isAlive 
                    ? 'shadow-[0_0_20px_rgba(16,185,129,0.15)] hover:shadow-[0_0_30px_rgba(16,185,129,0.3)]' 
                    : 'shadow-[0_0_20px_rgba(239,68,68,0.15)] hover:shadow-[0_0_30px_rgba(239,68,68,0.3)]'
                }`}
              >
                {/* Glowing Border Background Gradient */}
                <div className={`absolute inset-0 bg-gradient-to-br opacity-50 transition-opacity duration-500 group-hover:opacity-100 ${
                  isAlive ? 'from-emerald-500/50 to-emerald-900/50' : 'from-red-500/50 to-red-900/50'
                }`} />
                
                {/* Internal Glassmorphism Card */}
                <div className="relative h-full bg-slate-900/90 backdrop-blur-xl p-6 rounded-2xl flex flex-col justify-between border border-white/5">
                  <div>
                    {/* Status Pip & Timestamp */}
                    <div className="flex justify-between items-start mb-4">
                      <div className="flex items-center gap-2">
                        <div className={`h-2 w-2 rounded-full ${isAlive ? 'bg-emerald-400 shadow-[0_0_10px_#34d399]' : 'bg-red-400 shadow-[0_0_10px_#f87171]'}`} />
                        <span className={`text-xs font-bold tracking-wider uppercase ${isAlive ? 'text-emerald-400' : 'text-red-400'}`}>
                          {isAlive ? 'Healthy' : 'Dead'}
                        </span>
                      </div>
                      <span className="text-xs font-mono text-slate-500 bg-slate-950 px-2 py-1 rounded-md border border-slate-800" title="Last Seen Epoch Timestamp">
                        {worker.last_seen}
                      </span>
                    </div>
                    
                    <h3 className="text-xl font-semibold mb-1 text-slate-200 truncate" title={worker.id}>
                      {worker.id}
                    </h3>
                  </div>

                  {/* Task Execution Button */}
                  <button
                    onClick={() => handleSendTask(worker.id)}
                    disabled={!isAlive}
                    className={`mt-6 w-full py-2.5 rounded-lg flex justify-center items-center gap-2 font-medium text-sm transition-all duration-300 disabled:opacity-50 disabled:cursor-not-allowed ${
                      isAlive 
                        ? 'bg-emerald-500/10 text-emerald-400 hover:bg-emerald-500/20 border border-emerald-500/20 hover:border-emerald-500/40' 
                        : 'bg-slate-800 text-slate-500 border border-slate-700'
                    }`}
                  >
                    <svg className="w-4 h-4" fill="none" stroke="currentColor" viewBox="0 0 24 24">
                      <path strokeLinecap="round" strokeLinejoin="round" strokeWidth="2" d="M13 10V3L4 14h7v7l9-11h-7z" />
                    </svg>
                    Send New Task
                  </button>
                </div>
              </div>
            );
          })}
          
          {/* Empty State Fallback */}
          {workers.length === 0 && (
            <div className="col-span-full py-24 text-center">
              <div className="inline-flex items-center justify-center p-4 bg-slate-900/50 rounded-full mb-4 shadow-inner border border-slate-800">
                <svg className="w-8 h-8 text-slate-600 animate-pulse" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                  <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M19.428 15.428a2 2 0 00-1.022-.547l-2.387-.477a6 6 0 00-3.86.517l-.318.158a6 6 0 01-3.86.517L6.05 15.21a2 2 0 00-1.806.547M8 4h8l-1 1v5.172a2 2 0 00.586 1.414l5 5c1.26 1.26.367 3.414-1.415 3.414H4.828c-1.782 0-2.674-2.154-1.414-3.414l5-5A2 2 0 009 10.172V5L8 4z" />
                </svg>
              </div>
              <h3 className="text-xl font-medium text-slate-400 tracking-wide">Awaiting Telemetry...</h3>
              <p className="text-slate-600 mt-2 text-sm">Waiting for workers to establish connection with gRPC.</p>
            </div>
          )}
        </div>
      </div>
    </div>
  );
};

export default WorkerDashboard;
