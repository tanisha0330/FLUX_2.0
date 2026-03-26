#include <iostream>
#include <cstring>
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif

int main() {
#ifdef _WIN32
    // Initialize Winsock on Windows
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    // 1. Create a socket
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket < 0) {
        std::cerr << "Failed to create socket." << std::endl;
        return 1;
    }

    // 2. Setup address structure to point to localhost:8080
    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8081);
    
    // Convert IPv4 address from text to binary form
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (serverAddress.sin_addr.s_addr == INADDR_NONE) {
        std::cerr << "Invalid address." << std::endl;
        return 1;
    }

    // 3. Connect to the Master
    if (connect(clientSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0) {
        std::cerr << "Failed to connect to Master on 127.0.0.1:8080" << std::endl;
        return 1;
    }

    std::cout << "Connected to Master!" << std::endl;

    // 4. Send HEARTBEAT every 2 seconds
    const char* heartbeatMsg = "HEARTBEAT";
    while (true) {
        send(clientSocket, heartbeatMsg, strlen(heartbeatMsg), 0);
        std::cout << "Sent HEARTBEAT" << std::endl;
        
        // Sleep for 2 seconds
#ifdef _WIN32
        Sleep(2000);
#else
        sleep(2);
#endif
    }

    // 5. Cleanup (We won't easily reach here due to the infinite loop, but it's good practice)
#ifdef _WIN32
    closesocket(clientSocket);
    WSACleanup();
#else
    close(clientSocket);
#endif

    return 0;
}
