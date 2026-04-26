#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include <string>

int main() {
    const wchar_t* pipeName = L"\\\\.\\pipe\\kaspersky_stats";

    std::cout << "Connecting to server...\n";

    HANDLE pipe = INVALID_HANDLE_VALUE;

   
    for (int i = 0; i < 10; i++) {
        pipe = CreateFileW(
            pipeName,
            GENERIC_READ,
            0,
            NULL,
            OPEN_EXISTING,
            0,
            NULL
        );

        if (pipe != INVALID_HANDLE_VALUE) break;

        
        if (GetLastError() == ERROR_PIPE_BUSY) {
            WaitNamedPipeW(pipeName, 2000);
        }
        else {
            std::cerr << "Failed to open pipe, error: "
                << GetLastError() << "\n";
            return 1;
        }
    }

    if (pipe == INVALID_HANDLE_VALUE) {
        std::cerr << "Cannot connect to pipe\n";
        return 1;
    }

    std::cout << "Connected. Statistics:\n";
    std::cout << "------------------------\n";

    char buffer[4096];
    DWORD bytesRead;
    std::string result;

    while (ReadFile(pipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL)
        && bytesRead > 0) {
        buffer[bytesRead] = '\0';
        result += buffer;
    }

    std::cout << result;
    std::cout << "------------------------\n";

    CloseHandle(pipe);
    return 0;
}