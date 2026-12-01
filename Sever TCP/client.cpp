#include "common.h"
#include "net.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

static socket_t g_sock = INVALID_SOCK;

void recv_loop() {
    char buf[1024];
    while (true) {
        int n = net_recv(g_sock, buf, sizeof(buf) - 1);
        if (n <= 0) {
            std::cout << "\nServer closed connection.\n";
            std::exit(0);
        }
        buf[n] = '\0';
        std::cout << buf << std::flush;
    }
}

// Меню входа/регистрации. true, если сервер ответил OK.
bool auth_dialog() {
    std::string choice, login, pass;
    while (true) {
        std::cout << "1) login  2) register\n> ";
        std::getline(std::cin, choice);
        if (choice == "1") choice = CMD_LOGIN;
        else if (choice == "2") choice = CMD_REG;
        else continue;

        std::cout << "login: ";
        std::getline(std::cin, login);
        std::cout << "password: ";
        std::getline(std::cin, pass);

        std::string req = choice + " " + login + " " + pass + "\n";
        net_send(g_sock, req.c_str(), (int)req.size());

        char buf[256] = {};
        int n = net_recv(g_sock, buf, sizeof(buf) - 1);
        if (n <= 0) return false;
        std::string resp(buf, n);

        if (resp.rfind(RSP_OK, 0) == 0) {
            std::cout << resp;
            return true;
        }
        std::cout << "Failed: " << resp << "Try again.\n";
    }
}

int main() {
    if (!net_init()) { fprintf(stderr, "WSAStartup failed\n"); return 1; }

    g_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (g_sock == INVALID_SOCK) { net_perror("socket"); return 1; }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(DEFAULT_PORT);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(g_sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
        net_perror("connect");
        return 1;
    }

    if (!auth_dialog()) return 1;

    std::thread(recv_loop).detach();
    std::cout << "Chat started. Type a message, /quit to exit.\n";

    std::string line;
    while (std::getline(std::cin, line)) {
        std::string msg = line + "\n";
        net_send(g_sock, msg.c_str(), (int)msg.size());
        if (line == "/quit") break;
    }
    close_socket(g_sock);
    net_cleanup();
    return 0;
}
