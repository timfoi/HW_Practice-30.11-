#define WIN32_LEAN_AND_MEAN

#include <winsock2.h>
#include <ws2tcpip.h>
#include <mswsock.h>
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

const uint16_t PORT = 12345;

size_t wloop(int& err, SOCKET sock, const char* buf, size_t count) {
    err = 0;
    size_t total = 0;
    while (total < count) {
        int n = send(sock, buf + total, static_cast<int>(count - total), 0);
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

int main(int argc, char** argv) {
    if (argc != 3) {
        std::printf("Usage: %s <output_name> <input_file>\n", argv[0]);
        return 1;
    }

    if (argv[1][0] == '\0') {
        std::printf("Empty output filename\n");
        return 1;
    }

    HANDLE file = CreateFileA(
        argv[2],
        GENERIC_READ,
        FILE_SHARE_READ,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
        nullptr
    );
    if (file == INVALID_HANDLE_VALUE) {
        std::printf("CreateFileA failed: %lu\n", GetLastError());
        return 1;
    }

    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::printf("WSAStartup failed\n");
        CloseHandle(file);
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        std::printf("socket failed: %d\n", WSAGetLastError());
        WSACleanup();
        CloseHandle(file);
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::printf("connect failed: %d\n", WSAGetLastError());
        closesocket(sock);
        WSACleanup();
        CloseHandle(file);
        return 1;
    }

    char name[64] = {};
    size_t len = std::strlen(argv[1]);
    if (len > 63) {
        len = 63;
    }
    std::memcpy(name, argv[1], len);

    int err = 0;
    size_t sent = wloop(err, sock, name, 63);
    if (sent != 63) {
        std::printf("Failed to send filename: %d\n", err);
        closesocket(sock);
        WSACleanup();
        CloseHandle(file);
        return 1;
    }

    if (!TransmitFile(sock, file, 0, 0, nullptr, nullptr, 0)) {
        std::printf("TransmitFile failed: %d\n", WSAGetLastError());
        closesocket(sock);
        WSACleanup();
        CloseHandle(file);
        return 1;
    }

    shutdown(sock, SD_SEND);
    CloseHandle(file);
    closesocket(sock);
    WSACleanup();

    std::printf("Sent file: %s -> %s\n", argv[2], name);
    return 0;
}
