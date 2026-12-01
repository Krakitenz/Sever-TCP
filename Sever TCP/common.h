#pragma once

#include <string>

constexpr int    DEFAULT_PORT = 5555;
constexpr size_t MAX_LINE = 200;  
constexpr size_t MAX_LOGIN = 63;  

// Команды протокола аутентификации
constexpr const char* CMD_REG = "REG";
constexpr const char* CMD_LOGIN = "LOGIN";

// Ответы сервера
constexpr const char* RSP_OK = "OK";
constexpr const char* RSP_ERR_PASS = "ERR wrong password\n";
constexpr const char* RSP_ERR_NOUSER = "ERR user not found\n";
constexpr const char* RSP_ERR_EXISTS = "ERR user already exists\n";
constexpr const char* RSP_ERR_CRED = "ERR wrong login or password\n";
constexpr const char* RSP_ERR_FORMAT = "ERR bad format (REG/LOGIN login pass)\n";
constexpr const char* RSP_ERR_DB = "ERR db error\n";
constexpr const char* RSP_ERR_FIRST = "ERR use REG or LOGIN first\n";
