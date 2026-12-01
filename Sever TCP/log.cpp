#include "log.h"

#include <windows.h>  

#include <cstdio>
#include <ctime>
#include <mutex>
#include <string>

#include <fmt/format.h>

namespace logger {

    namespace {

        std::mutex og_mutex;
        FILE* og_file = nullptr;

        const char* tag(Level level) {
            switch (level) {
            case Level::Info:  return "INFO ";
            case Level::Warn:  return "WARN ";
            default:           return "ERROR";
            }
        }

        void write(Level level, const std::string& msg) {
            std::lock_guard<std::mutex> lk(og_mutex);

            auto now = std::time(nullptr);
            std::tm localTime{};
            localtime_s(&localTime, &now);
            char ts[9]{};
            std::strftime(ts, sizeof(ts), "%H:%M:%S", &localTime);
            std::string line = fmt::format("[{}] [{}] {}", ts, tag(level), msg);

            fmt::print(stdout, "{}", line);
            if (og_file) {
                fmt::print(og_file, "{}", line);
                fflush(og_file);   
            }
        }

    } 

    void set_file(const std::string& path) {
        std::lock_guard<std::mutex> lk(og_mutex);
        if (og_file) { fclose(og_file); og_file = nullptr; }
        if (!path.empty()) {
            if (fopen_s(&og_file, path.c_str(), "ab") != 0) {
                fmt::print(stderr, "logger: cannot open {}\n", path);
                og_file = nullptr;
            }
        }
    }

    void info(const std::string& msg) { write(Level::Info, msg); }
    void warn(const std::string& msg) { write(Level::Warn, msg); }
    void error(const std::string& msg) { write(Level::Error, msg); }

} 
