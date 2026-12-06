#define WIN32_LEAN_AND_MEAN

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <cstdint>
#include <cstdio>

const uint16_t PORT = 12345;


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

    std::printf("Receiving file: %s\n", name);

    closesocket(client);
    closesocket(server);
    WSACleanup();
    return 0;
}
