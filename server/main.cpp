#define WIN32_LEAN_AND_MEAN

#include "checker.hpp"
#include "json.hpp"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <map>

#pragma comment(lib, "ws2_32.lib")

using json = nlohmann::json;


struct Statistics {
    std::mutex mtx;                        
    int totalFiles = 0;                    
    std::map<std::string, int> detections; 
};


Statistics stats;

std::atomic<bool> running{ true };






void updateStats(const std::vector<std::string>& found) {
    std::lock_guard<std::mutex> lock(stats.mtx);
    stats.totalFiles++;
    for (const auto& pattern : found) {
        stats.detections[pattern]++;
    }
}


void handleClient(
    SOCKET clientSock,
    const std::vector<std::string>& patterns)
{
    
    std::string content;
    char buffer[4096]; 
    int received;

    
    while ((received = recv(clientSock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[received] = '\0'; 
        content += buffer;       
    }

    std::cout << "Received file, size: " << content.size() << " bytes\n";

    
    std::vector<std::string> found = checkFile(content, patterns);

    
    std::string response;
    if (found.empty()) {
        response = "CLEAN: No threats detected";
    }
    else {
        response = "THREAT DETECTED: ";
        for (const auto& p : found) {
            response += p + " ";
        }
    }
    
    updateStats(found);

    send(clientSock, response.c_str(), (int)response.size(), 0);

    closesocket(clientSock);

    std::cout << "Client handled: " << response << "\n";
}


void pipeThread() {
    
    const wchar_t* pipeName = L"\\\\.\\pipe\\kaspersky_stats";

    while (running) {
        HANDLE pipe = CreateNamedPipeW(
            pipeName,
            PIPE_ACCESS_OUTBOUND,
            PIPE_TYPE_MESSAGE | PIPE_WAIT,
            1,
            1024,
            1024,
            0,
            NULL
        );

        if (pipe == INVALID_HANDLE_VALUE) {
            std::cerr << "Failed to create pipe\n";
            std::this_thread::sleep_for(std::chrono::seconds(1));
            continue;
        }

        std::cout << "Pipe created, waiting for stats client...\n";

        BOOL connected = ConnectNamedPipe(pipe, NULL);
        std::cout << "ConnectNamedPipe result: " << connected
            << " error: " << GetLastError() << "\n";
        if (connected || GetLastError() == ERROR_PIPE_CONNECTED) {
            std::string statsData;
            {
                
                std::lock_guard<std::mutex> lock(stats.mtx);
                statsData = "Total files checked: " +
                    std::to_string(stats.totalFiles) + "\n";
                statsData += "Detections:\n";
                if (stats.detections.empty()) {
                    statsData += "  None\n";
                }
                else {
                    for (const auto& [pattern, count] : stats.detections) {
                        statsData += "  " + pattern +
                            ": " + std::to_string(count) + "\n";
                    }
                }
            }

            
            DWORD written;
            WriteFile(
                pipe,                          
                statsData.c_str(),             
                (DWORD)statsData.size(),       
                &written,                      
                NULL                           
            );
        }

        
        DisconnectNamedPipe(pipe);
        CloseHandle(pipe);
    }
}


BOOL WINAPI signalHandler(DWORD signal) {
    if (signal == CTRL_C_EVENT) {
        std::cout << "\nShutting down...\n";
        running = false; 
        return TRUE;
    }
    return FALSE;
}


int main(int argc, char* argv[]) {
    
    if (argc != 3) {
        std::cerr << "Usage: server <config> <port>\n";
        return 1;
    }

    std::string configPath = argv[1];
    int port = std::stoi(argv[2]);

    
    std::vector<std::string> patterns = loadPatterns(configPath);
    if (patterns.empty()) {
        std::cerr << "No patterns loaded\n";
        return 1;
    }

    
    SetConsoleCtrlHandler(signalHandler, TRUE);

    
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }

    
    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        std::cerr << "Socket failed\n";
        WSACleanup();
        return 1;
    }

    int opt = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR,
        (char*)&opt, sizeof(opt));

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    
    if (bind(listenSock, (sockaddr*)&serverAddr, sizeof(serverAddr))
        == SOCKET_ERROR) {
        std::cerr << "Bind failed\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    
    if (listen(listenSock, 10) == SOCKET_ERROR) {
        std::cerr << "Listen failed\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    std::cout << "Server listening on port " << port << "\n";

    
    std::thread pipe(pipeThread);
    pipe.detach(); 

    
    std::vector<std::thread> clientThreads;

   
    while (running) {
        
        SOCKET clientSock = accept(listenSock, NULL, NULL);

        if (clientSock == INVALID_SOCKET) {
            if (running) {
                std::cerr << "Accept failed\n";
            }
            break;
        }

        std::cout << "New client connected\n";

        
        clientThreads.emplace_back([patterns, clientSock]() {
            handleClient(clientSock, patterns);
            });
    }

    
    for (auto& t : clientThreads) {
        if (t.joinable()) {
            t.join();
        }
    }

    closesocket(listenSock);
    WSACleanup();
    std::cout << "Server stopped\n";
    return 0;
}