#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: client <filepath> <port>\n";
        return 1;
    }

    std::string filepath = argv[1];
    int port = std::stoi(argv[2]);

    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Cannot open file: " << filepath << "\n";
        return 1;
    }
    std::stringstream ss;
    ss << file.rdbuf();
    std::string content = ss.str();
    file.close();

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }
    
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET; 
    serverAddr.sin_port = htons(port); 
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    
    if (connect(sock, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Connect failed\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    std::cout << "Connected to server\n";

    
    int sent = send(sock, content.c_str(), (int)content.size(), 0);
    if (sent == SOCKET_ERROR) {
        std::cerr << "Send failed\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    shutdown(sock, SD_SEND);

    char buffer[1024];
    std::string response;
    int received;
    while ((received = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[received] = '\0';
        response += buffer;
    }

    std::cout << "Result: " << response << "\n";

    closesocket(sock);
    WSACleanup();

    return 0;
}