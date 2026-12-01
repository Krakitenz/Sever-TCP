#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

using socket_t = SOCKET;
constexpr socket_t INVALID_SOCK = INVALID_SOCKET;

inline bool net_init() {
    WSADATA w;
    return WSAStartup(MAKEWORD(2, 2), &w) == 0;
}
inline void net_cleanup() { WSACleanup(); }
inline void close_socket(socket_t s) { closesocket(s); }
inline int  net_recv(socket_t s, char* buf, int len) { return recv(s, buf, len, 0); }
inline int  net_send(socket_t s, const char* buf, int len) { return send(s, buf, len, 0); }
inline int  net_last_error() { return WSAGetLastError(); }
