#include "common.h"
#include "database.h"
#include "log.h"
#include "net.h"

#include <fmt/format.h>
#include <windows.h>

#include <algorithm>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct Client {
    socket_t    sock;
    std::string name;
};

static std::mutex          g_clients_mutex;  
static std::vector<Client> g_clients;

bool recv_line(socket_t sock, std::string& out) {
    char buf[1];
    out.clear();
    while (true) {
        int n = net_recv(sock, buf, 1);
        if (n <= 0) return false;
        if (buf[0] == '\n') return true;
        if (buf[0] != '\r') out += buf[0];
        if (out.size() > MAX_LINE) return false;
    }
}

void send_all(const std::string& msg, socket_t except_sock = INVALID_SOCK) {
    std::lock_guard<std::mutex> lk(g_clients_mutex);
    for (auto& c : g_clients) {
        if (c.sock == except_sock) continue;
        if (net_send(c.sock, msg.c_str(), (int)msg.size()) < 0)
            logger::warn(fmt::format("send to {} failed (WSA {})\n",
                c.name, net_last_error()));
    }
}

// Отправка одного ответа + короткая обёртка, чтобы не таскать strlen
void reply(socket_t sock, const char* text) {
    net_send(sock, text, (int)strlen(text));
}

// --- Аутентификация. true — клиент допущен, name заполнен ---
bool authenticate(socket_t sock, std::string& name) {
    while (true) {
        std::string line;
        if (!recv_line(sock, line)) return false;

        char cmd[16], login[64], pass[64];
        if (sscanf_s(line.c_str(), "%15s %63s %63s", cmd, sizeof(cmd), login, sizeof(login), pass, sizeof(pass)) != 3) {
            reply(sock, RSP_ERR_FORMAT);
            continue;
        }
        if (strcmp(cmd, CMD_REG) == 0) {
            if (db::user_exists(login)) {
                reply(sock, RSP_ERR_EXISTS);
            }
            else if (db::register_user(login, pass)) {
                logger::info(fmt::format("registered new user '{}'\n", login));
                reply(sock, "OK registered\n");
                name = login;
                return true;
            }
            else {
                reply(sock, RSP_ERR_DB);
            }
        }
        else if (strcmp(cmd, CMD_LOGIN) == 0) {
            switch (db::login(login, pass)) {
            case db::LoginResult::Ok:
                reply(sock, "OK welcome\n");
                name = login;
                return true;
            case db::LoginResult::NoSuchUser:
                reply(sock, RSP_ERR_NOUSER);
                break;
            case db::LoginResult::WrongPassword:
                logger::warn(fmt::format("wrong password for '{}'\n", login));
                reply(sock, RSP_ERR_PASS);
                break;
            }
        }
        else {
            reply(sock, RSP_ERR_FIRST);
        }
    }
}

void client_thread(socket_t sock) {
    std::string name;
    if (!authenticate(sock, name)) { close_socket(sock); return; }

    logger::info(fmt::format("[+] {} connected\n", name));
    {
        std::lock_guard<std::mutex> lk(g_clients_mutex);
        g_clients.push_back({ sock, name });
    }
    send_all(fmt::format("*** {} joined the chat ***\n", name), sock);

    std::string line;
    while (recv_line(sock, line)) {
        if (line.empty()) continue;
        if (line == "/quit") break;

        send_all(fmt::format("[{}] {}\n", name, line));
        logger::info(fmt::format("[chat] [{}] {}\n", name, line));  // и в лог
    }

    logger::info(fmt::format("[-] {} disconnected\n", name));
    {
        std::lock_guard<std::mutex> lk(g_clients_mutex);
        g_clients.erase(std::remove_if(g_clients.begin(), g_clients.end(),
            [sock](const Client& c) { return c.sock == sock; }),
            g_clients.end());
    }
    send_all(fmt::format("*** {} left the chat ***\n", name));
    close_socket(sock);
}

int main() {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    if (!net_init()) { logger::error("WSAStartup failed\n"); return 1; }
    if (!db::init("users.db")) return 1;

    logger::set_file("server.log");  

    socket_t server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCK) {
        logger::error(fmt::format("socket failed (WSA {})\n", net_last_error()));
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(DEFAULT_PORT);

    if (bind(server, (sockaddr*)&addr, sizeof(addr)) < 0) {
        logger::error(fmt::format("bind failed (WSA {})\n", net_last_error()));
        return 1;
    }
    listen(server, 16);
    logger::info(fmt::format("Server listening on port {}\n", DEFAULT_PORT));

    while (true) {
        socket_t sock = accept(server, nullptr, nullptr);
        if (sock == INVALID_SOCK) {
            logger::warn(fmt::format("accept failed (WSA {})\n", net_last_error()));
            continue;
        }
        std::thread(client_thread, sock).detach();
    }
}
