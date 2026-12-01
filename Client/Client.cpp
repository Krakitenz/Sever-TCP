#include "common.h"
#include "net.h"

#include <fmt/format.h>
#include <windows.h>

#include <cstring>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

static socket_t g_sock = INVALID_SOCK;
static std::mutex g_output_mutex;
static std::string g_pending_output;

void queue_output(const char* text, size_t size) {
    std::lock_guard<std::mutex> lock(g_output_mutex);
    g_pending_output.append(text, size);
}

void print_pending_output() {
    std::string pending;
    {
        std::lock_guard<std::mutex> lock(g_output_mutex);
        pending.swap(g_pending_output);
    }
    if (!pending.empty()) {
        fmt::print("\r\n{}", pending);
        if (pending.back() != '\n') fmt::print("\n");
    }
}

void recv_loop() {
    char buf[1024];
    while (true) {
        int n = net_recv(g_sock, buf, sizeof(buf) - 1);
        if (n <= 0) {
            constexpr char message[] = "Server closed connection.\n";
            queue_output(message, sizeof(message) - 1);
            return;
        }
        queue_output(buf, static_cast<size_t>(n));
    }
}

std::string read_response() {
    char buf[256] = {};
    int n = net_recv(g_sock, buf, sizeof(buf) - 1);
    if (n <= 0) return {};
    return std::string(buf, n);
}

bool send_cmd(const std::string& cmd, const std::string& login, const std::string& pass) {
    std::string req = fmt::format("{} {} {}\n", cmd, login, pass);
    net_send(g_sock, req.c_str(), (int)req.size());

    std::string resp = read_response();
    if (resp.empty()) return false;

    if (resp.rfind(RSP_OK, 0) == 0) {
        fmt::print("{}", resp);
        return true;
    }
    fmt::print("{}", resp);
    return false;
}

bool auth_dialog() {
    std::string choice, login, pass;

    while (true) {
        fmt::print("1) login  2) register\n> ");
        std::getline(std::cin, choice);
        if (choice == "1") { choice = CMD_LOGIN; break; }
        else if (choice == "2") { choice = CMD_REG;   break; }
    }

    fmt::print("login: ");
    std::getline(std::cin, login);

    while (true) {
        fmt::print("password: ");
        std::getline(std::cin, pass);

        std::string req = fmt::format("{} {} {}\n", choice, login, pass);
        net_send(g_sock, req.c_str(), (int)req.size());

        std::string resp = read_response();
        if (resp.empty()) return false;  

        if (resp.rfind(RSP_OK, 0) == 0) {
            fmt::print("{}", resp);
            return true;
        }
        if (resp == RSP_ERR_PASS) {      
            fmt::print("Wrong password. Try again.\n");
            continue;
        }
        if (resp == RSP_ERR_NOUSER) {   
            fmt::print("User not found. Start over.\n");
            return auth_dialog();
        }
        if (resp == RSP_ERR_EXISTS) {    
            fmt::print("{}", resp);
            return auth_dialog();
        }
        fmt::print("{}", resp);
    }
}

int main() {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    if (!net_init()) {
        fmt::print(stderr, "WSAStartup failed ({}).\n", net_last_error());
        return 1;
    }

    g_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (g_sock == INVALID_SOCK) {
        fmt::print(stderr, "socket failed (WSA {})\n", net_last_error());
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(DEFAULT_PORT);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(g_sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
        fmt::print(stderr, "connect failed (WSA {})\n", net_last_error());
        return 1;
    }

    if (!auth_dialog()) return 1;

    std::thread receiver(recv_loop);
    fmt::print("Chat started. Type a message, /quit to exit.\n");

    std::string line;
    while (true) {
        fmt::print("> ");
        if (!std::getline(std::cin, line)) break;
        print_pending_output();

        std::string msg = fmt::format("{}\n", line);
        net_send(g_sock, msg.c_str(), (int)msg.size());
        if (line == "/quit") break;
    }
    shutdown(g_sock, SD_BOTH);
    close_socket(g_sock);
    receiver.join();
    print_pending_output();
    net_cleanup();
    return 0;
}
