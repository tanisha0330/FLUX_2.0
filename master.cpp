#include <iostream>
#include <cstring>
#include <string>

#ifdef _WIN32
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib") // Tell linker to include winsock library
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
#endif
#include <thread>
#include <vector>

void handle_client(int clientSocket) {
    char buffer[1024] = {0};
    while (true) {
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (bytesReceived <= 0) {
            std::cout << "Worker disconnected." << std::endl;
            break;
        }

        std::string message(buffer, bytesReceived);
        if (message == "HEARTBEAT") {
            std::cout << "Worker Alive" << std::endl;
        }
        
        // Clear buffer for the next message
        memset(buffer, 0, sizeof(buffer));
    }

#ifdef _WIN32
    closesocket(clientSocket);
#else
    close(clientSocket);
#endif
}

int main() {
#ifdef _WIN32
    // Initialize Winsock on Windows
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    // 1. Create a socket
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        std::cerr << "Failed to create socket." << std::endl;
        return 1;
    }

    // 2. Bind the socket to IP/Port
    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8081);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0) {
        std::cerr << "Bind failed." << std::endl;
        return 1;
    }

    // 3. Listen for incoming connections
    if (listen(serverSocket, 1) < 0) {
        std::cerr << "Listen failed." << std::endl;
        return 1;
    }
    
    std::cout << "Master listening on port 8080..." << std::endl;

    // 4. Accept client (Worker) connections in a loop
    std::vector<std::thread> threads;
    while (true) {
        int clientSocket = accept(serverSocket, nullptr, nullptr);
        if (clientSocket < 0) {
            std::cerr << "Accept failed." << std::endl;
            continue;
        }
        std::cout << "Worker connected!" << std::endl;
        threads.emplace_back(std::thread(handle_client, clientSocket));
    }

    // Join threads (unreachable in infinite loop but good practice)
    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }

    // 6. Cleanup
#ifdef _WIN32
    closesocket(serverSocket);
    WSACleanup();
#else
    close(serverSocket);
#endif

    return 0;
}
