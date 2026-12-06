#define WIN32_LEAN_AND_MEAN

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <cstdint>
#include <cstdio>

const uint16_t PORT = 12345;
const size_t BUF_SIZE = 65536;

size_t rloop(int& err, SOCKET sock, char* buf, size_t count) {
    err = 0;
    size_t total = 0;
    while (total < count) {
        int n = recv(sock, buf + total, static_cast<int>(count - total), 0);
        if (n == SOCKET_ERROR) {
            err = WSAGetLastError();
            break;
        }
        if (n == 0) {
            break;
        }
        total += static_cast<size_t>(n);
    }
    return total;
}

int main() {
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::printf("WSAStartup failed\n");
        return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == INVALID_SOCKET) {
        std::printf("socket failed: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(server, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::printf("bind failed: %d\n", WSAGetLastError());
        closesocket(server);
        WSACleanup();
        return 1;
    }

    if (listen(server, SOMAXCONN) == SOCKET_ERROR) {
        std::printf("listen failed: %d\n", WSAGetLastError());
        closesocket(server);
        WSACleanup();
        return 1;
    }

    SOCKET client = accept(server, nullptr, nullptr);
    if (client == INVALID_SOCKET) {
        std::printf("accept failed: %d\n", WSAGetLastError());
        closesocket(server);
        WSACleanup();
        return 1;
    }

    char name[64] = {};
    int err = 0;
    size_t got = rloop(err, client, name, 63);
    if (got != 63 || name[0] == '\0') {
        std::printf("Failed to read filename: %d\n", err);
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    HANDLE file = CreateFileA(
        name,
        GENERIC_WRITE,
        0,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
        nullptr
    );
    if (file == INVALID_HANDLE_VALUE) {
        std::printf("CreateFileA failed: %lu\n", GetLastError());
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    char buf[BUF_SIZE] = {};
    bool ok = true;
    while (ok) {
        int n = recv(client, buf, sizeof(buf), 0);
        if (n > 0) {
            DWORD offset = 0;
            while (offset < static_cast<DWORD>(n)) {
                DWORD written = 0;
                if (!WriteFile(file, buf + offset, static_cast<DWORD>(n) - offset, &written, nullptr) || written == 0) {
                    std::printf("WriteFile failed: %lu\n", GetLastError());
                    ok = false;
                    break;
                }
                offset += written;
            }
        } else if (n == 0) {
            break;
        } else {
            std::printf("recv failed: %d\n", WSAGetLastError());
            ok = false;
            break;
        }
    }

    CloseHandle(file);
    closesocket(client);
    closesocket(server);
    WSACleanup();

    if (!ok) {
        return 1;
    }

    std::printf("Saved file: %s\n", name);
    return 0;
}
